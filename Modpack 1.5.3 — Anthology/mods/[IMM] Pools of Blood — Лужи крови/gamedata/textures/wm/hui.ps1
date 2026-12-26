$nvtt = "C:\Program Files\NVIDIA Corporation\NVIDIA Texture Tools\nvtt_export.exe"
# & $nvtt -help
foreach ($i in 0..359) {
    # magick convert .\wm_blood_step1.png -channel RGBA -separate -distort SRT "-$i" -shave 250 -resize 256 -combine ".\wm_blood_step_$i.png"
    # & $nvtt -o ".\wm_blood_step_$i.dds" -f 18 -q 3 --no-mips --mip-filter 1 ".\wm_blood_step_$i.png"
    # Remove-Item -Path ".\wm_blood_step_$i.png" -Force
    # Copy-Item -Path ".\wm_blood_step_0.thm" -Destination ".\wm_blood_step_$i.thm" -Force
}

$j = 2
for ($i = 3; $i -le 33; $i = $i + 3) {
    $r = $i * 10
    magick convert .\wm_blood_pool_1.dds -channel RGBA -separate -distort SRT "-$r" -combine ".\wm_blood_pool_$j.png"
    & $nvtt -o ".\wm_blood_pool_$j.dds" -f 18 -q 3 --no-mips --mip-filter 1 ".\wm_blood_pool_$j.png"
    Remove-Item -Path ".\wm_blood_pool_$j.png" -Force
    Copy-Item -Path ".\wm_blood_pool_1.thm" -Destination ".\wm_blood_pool_$j.thm" -Force
    $j = $j + 1
}

$j = 14
for ($i = 3; $i -le 33; $i = $i + 3) {
    $r = $i * 10
    magick convert .\wm_blood_pool_13.dds -channel RGBA -separate -distort SRT "-$r" -combine ".\wm_blood_pool_$j.png"
    & $nvtt -o ".\wm_blood_pool_$j.dds" -f 18 -q 3 --no-mips --mip-filter 1 ".\wm_blood_pool_$j.png"
    Remove-Item -Path ".\wm_blood_pool_$j.png" -Force
    Copy-Item -Path ".\wm_blood_pool_13.thm" -Destination ".\wm_blood_pool_$j.thm" -Force
    $j = $j + 1
}
