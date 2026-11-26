# RT-Thread and D213 porting

For D213, use the Luban-Lite integration carrying the `rt-aic8800` gitlink.
Build in a separate checkout if the SDK has an active product configuration.
Use the SDK's configured ArtInChip toolchain and packaging utilities.

```sh
git submodule update --init packages/third-party/rt-aic8800 packages/third-party/cherryusb
scons --apply-def=d21x_demo128-nand-carplay_baremetal_bootloader_defconfig
scons -j8
scons --apply-def=d21x_demo128-nand-carplay_rt-thread_helloworld_rt-aic8800_defconfig
scons -j8
```

The SDK selects one AIC8800 backend for the selected module. Existing
defconfigs default to the vendor backend. The diagnostic option is limited to
the D40 `helloworld` target. Board pin initialization powers the existing
SDMC2 module through the SDK's general wireless GPIO support. There is no
additional Wi-Fi driver registration in the experiment.

For another BSP, source the package `Kconfig`, enable `RT_USING_SDIO`, use the
package SConscript, and pass the BSP-owned MMCSD host to
`rt_aic8800_sdio_snapshot()`. The RT-Thread port targets the Luban-Lite
MMCSD/SDIO API as its first compile reference. Confirm the API fields and
host locking behavior when choosing another RT-Thread version.
