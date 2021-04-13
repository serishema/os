rm fat.img
dd if=/dev/zero of=fat.img bs=1k count=1440
mformat -i fat.img -f 1440 ::
mmd -i fat.img ::/EFI
mmd -i fat.img ::/EFI/BOOT
mcopy -i fat.img ../gnu-efi/boot/BOOTX64.EFI ::/EFI/BOOT
mcopy -i fat.img ../uk/x64/debug/uk.exe ::/uk.exe
mcopy -i fat.img zap-light16.psf ::/zap-light16.psf