#!/usr/bin/env bash
# Run in NanoVNA-H root under WSL. No flashing or edits to the project.
set -euo pipefail
test -f ui.c && test -f NANOVNA_STM32_F303/STM32F303xC.ld || { echo "Run in NanoVNA-H"; exit 1; }
for tool in arm-none-eabi-{gcc,size} make tar; do command -v "$tool" >/dev/null || { echo "Missing $tool"; exit 1; }; done
out=$(mktemp -d "$HOME/Breeze-0058h-align.XXXXXX")
tmp=$(mktemp -d /tmp/breeze.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
echo "Results: $out"
version=$(git describe --tags 2>/dev/null || true)
tar --exclude=./.git --exclude=./build --exclude=./.dep --exclude=./tools/sim/build -cf - . | tar -xf - -C "$tmp"
report="$out/align.txt"
exec > >(tee "$report") 2>&1
arm-none-eabi-gcc -dumpfullversion
sha256sum ui.c Makefile
cd "$tmp"
unset USE_OPT USE_COPT MAKEFLAGS MFLAGS
cp Makefile Makefile.base
declare -A sizes
printf '%7s %10s %12s %12s %10s %10s %10s\n' Align H4.bin Free Saved_vs_16 .text .rodata .bss > "$out/table.txt"
for a in 16 8 4; do
  dir="$out/align$a"
  mkdir "$dir"
  sed "s/-falign-functions=16\\b/-falign-functions=$a/g" Makefile.base > Makefile
  echo "Збірка F303  -O2  -falign-functions=$a"
  args=(TARGET=F303 VERSION="$version")
  make -n "${args[@]}" > "$dir/commands.txt"
  awk -v flag="-falign-functions=$a" '/ -c .*ui\.c -o / {
    for(i=1;i<=NF;i++){if($i~/^-O/) opt=$i; if($i~/^-falign-functions=/) align=$i}
    found=1
  } END{exit !(found && opt=="-O2" && align==flag)}' "$dir/commands.txt" || {
    echo "Не підтверджено параметри компіляції. Перевір $dir/commands.txt"; exit 1;
  }
  if ! make "${args[@]}" -j"$(nproc)" >"$dir/build.log" 2>&1; then
    tail -25 "$dir/build.log"; echo "$dir/build.log"; exit 1
  fi
  sizes[$a]=$(stat -c %s build/H4.bin)
  arm-none-eabi-size -A build/H4.elf > "$dir/sections.txt"
  arm-none-eabi-size build/H4.elf
  read -r code ro bss < <(awk '{s[$1]=$2} END{print s[".text"],s[".rodata"],s[".bss"]}' "$dir/sections.txt")
  printf '%7d %10d %12d %12d %10s %10s %10s\n' "$a" "${sizes[$a]}" "$((223232-sizes[$a]))" "$((sizes[16]-sizes[$a]))" "$code" "$ro" "$bss" >> "$out/table.txt"
  mv build "$dir/"
  if [[ -d .dep ]]; then mv .dep "$dir/"; fi
done
cat "$out/table.txt"
echo "Додаткова економія 4 проти 8 байтів = $((sizes[8]-sizes[4])) Б"
if ((sizes[16]!=221496)); then echo 'Увага! Контрольна збірка відрізняється від 221496 Б для 0058h.'; fi
echo "Звіт $report"
