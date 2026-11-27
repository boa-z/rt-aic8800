from building import DefineGroup, GetCurrentDir

cwd = GetCurrentDir()
group = DefineGroup('rt-aic8800',
                    ['protocol/version.c', 'transport/sdio/command.c',
                     'port/rtthread/sdio.c', 'port/rtthread/rom_probe.c'],
                    depend=['RT_USING_RT_AIC8800'],
                    CPPPATH=[cwd + '/include'])
Return('group')
