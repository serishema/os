rm fat.img
dd if=/dev/zero of=fat.img bs=1k count=1440
mformat -i fat.img -f 1440 ::
mmd -i fat.img ::/EFI
mmd -i fat.img ::/EFI/BOOT
mcopy -i fat.img ../edk2/Build/MdeModule/DEBUG_VS2019/X64/ukboot/ukboot/OUTPUT/ukboot.efi ::/EFI/BOOT/bootx64.efi
mcopy -i fat.img ../uk/x64/debug/uk.exe ::/uk.exe
mcopy -i fat.img zap-light16.psf ::/zap-light16.psf