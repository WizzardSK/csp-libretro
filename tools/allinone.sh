#!/bin/bash
# Builds csp_libretro: every machine in one core.
#   tools/allinone.sh [platform=win|android] [machines...]
# STAGE=objects builds only the machines' objects (obj/allinone/<m>.o and a
# models.h line each), STAGE=link only links what obj/allinone holds; CI
# builds the objects in shards and links them in one job.
#
# Each machine is compiled as for its own core (Makefile.libretro), its
# objects are linked into one relocatable object, and every symbol that object
# defines gets the machine's name in front (<machine>__retro_run, ...), so the
# machines' classes of the same name (VM, MEMORY, IO ...), and the common code
# each compiles with its own defines, never meet. src/libretro/allinone.cpp
# then picks the machine (core option Machine) and forwards to it.
set -e
# started by a make (Makefile.allinone, the buildbot's make -C): its flags would
# have the makes below print "Entering directory" into the lists read from them
unset MAKEFLAGS MFLAGS MAKELEVEL
plat=
case "$1" in platform=*) plat=$1; shift;; esac
skip=" pc6001mk2 pc6001mk2sr pc6601 pc6601sr "
models="$*"
[ -z "$models" ] && models=$(ls vc++2017/*.vcxproj | xargs -n1 basename | sed 's/\.vcxproj$//')
CXX=${CXX:-g++}
LD=${LD:-ld}
NM=${NM:-nm}
OBJCOPY=${OBJCOPY:-objcopy}
# the libretro buildbot gives its share of the machine in NUMPROC
jobs=${NUMPROC:-$(nproc 2>/dev/null || echo 4)}
[ "$jobs" -ge 1 ] 2>/dev/null || jobs=1

out=obj/allinone
mkdir -p $out
STAGE=${STAGE:-all}
[ "$STAGE" != link ] && : > $out/models.h
[ "$STAGE" = link ] && models=
for m in $models; do
	case "$skip" in *" $m "*) continue;; esac
	make -s --no-print-directory -f Makefile.libretro MACHINE=$m $plat objects -j$jobs
	objs=$(make -s --no-print-directory -f Makefile.libretro MACHINE=$m $plat print-objects)
	# COMDAT groups (inline functions, templates) become plain sections: their
	# group names are no symbols the renaming below reaches, and the final link
	# would keep one machine's copy of a group for every machine
	if [ "$plat" = platform=win ]; then
		$LD -r -o $out/$m.o $objs
	else
		$LD -r --force-group-allocation -o $out/$m.o $objs
	fi
	# defined global and weak symbols get the machine's prefix; undefined
	# ones (the C and C++ libraries) stay as they are
	$NM -g --defined-only $out/$m.o | awk -v p="${m}__" 'NF >= 3 { print $3 " " p $3 }' > $out/$m.syms
	$OBJCOPY --redefine-syms=$out/$m.syms $out/$m.o
	# PE/COFF pairs the copies of an inline function by section name
	# (.text$<symbol>), not by its symbol: those sections get the prefix too
	if [ "$plat" = platform=win ]; then
		${OBJDUMP:-objdump} -h $out/$m.o | awk '$2 ~ /\$/ { print $2 }' | sort -u |
			awk -v p="${m}__" '{ i = index($0, "$"); print "--rename-section " $0 "=" substr($0, 1, i) p substr($0, i + 1) }' > $out/$m.secs
		[ -s $out/$m.secs ] && $OBJCOPY @$out/$m.secs $out/$m.o
	fi
	# the machine's name as its Windows build shows it
	flags=$(make -s --no-print-directory -f Makefile.libretro MACHINE=$m $plat print-flags)
	name=$(echo '#include "vm/vm.h"' | $CXX -E -dM -x c++ $flags - 2>/dev/null | sed -n 's/^#define DEVICE_NAME "\(.*\)"$/\1/p')
	[ -z "$name" ] && name=$m
	echo "CSP_MODEL($m, \"$name\")" >> $out/models.h
	# the machine's own objects are no longer needed
	rm -rf obj/$m
	echo "$m: $name"
done
echo "$(wc -l < $out/models.h) machines"
[ "$STAGE" = objects ] && exit 0

# the dispatcher, and the core
if [ "$plat" = platform=win ]; then
	target=csp_libretro.dll
	ldflags="-shared -static-libgcc -static-libstdc++ -Wl,--version-script=src/libretro/link.T"
elif [ "$plat" = platform=libounce ]; then
	target=csp_libretro_libounce.elf
	cpu=$(sed -n 's/^SWITCH2_CPU[ 	]*:=[ 	]*//p' $DEVKITPRO/libounce/switch2_cpu.mk)
	pic="$cpu -mtp=soft -fPIC -ftls-model=initial-exec -D__SWITCH__ -D__SWITCH2__ -D_GNU_SOURCE"
	ldflags="$pic -shared -specs=$DEVKITPRO/libounce/switch_shared.specs -L$DEVKITPRO/portlibs/switch2/lib/shared"
	ldflags="$ldflags -Wl,-soname,csp_libretro_libounce.nro -Wl,--version-script=src/libretro/link.T -Wl,-Bsymbolic"
elif [ "$plat" = platform=android ]; then
	# CXX, NM and OBJCOPY: the NDK's clang and LLVM tools, LD GNU ld for
	# aarch64 (the CI job)
	target=csp_libretro_android.so
	ldflags="-shared -static-libstdc++ -Wl,--version-script=src/libretro/link.T -Wl,-Bsymbolic"
	pic=-fPIC
else
	target=csp_libretro.so
	ldflags="-shared -static-libstdc++ -Wl,--version-script=src/libretro/link.T -Wl,-Bsymbolic"
	pic=-fPIC
fi
$CXX -O2 $pic -std=gnu++11 -Isrc/libretro -I$out -c src/libretro/allinone.cpp -o $out/allinone.o
models_o=$(sed -n 's/^CSP_MODEL(\([^,]*\),.*/\1/p' $out/models.h | sed "s|^|$out/|;s|$|.o|")
$CXX -o $target $out/allinone.o $models_o $ldflags -lm
ls -l $target
if [ "$plat" = platform=libounce ]; then
	$DEVKITPRO/tools/bin/elf2nro $target ${target%.elf}.nro
	ls -l ${target%.elf}.nro
fi
