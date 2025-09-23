SET PATH=C:\Keil_v5\ARM\ARMCC\Bin;d:\Backup\cursor\resources\app\bin;C:\Program Files (x86)\NetSarang\Xftp 6\;C:\Program Files (x86)\NetSarang\Xshell 6\;C:\Program Files (x86)\VMware\VMware Workstation\bin\;C:\Program Files\OpenSSL-Win64\bin;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0\;C:\Windows\System32\OpenSSH\;C:\Program Files\TortoiseSVN\bin;C:\Program Files\Git\cmd;C:\Users\Admin\AppData\Local\Programs\Python\Python310;E:\Qt\Qt5.14.2\Tools\QtCreator\bin;C:\Program Files\Microsoft SQL Server\120\Tools\Binn\;C:\Program Files\Microsoft SQL Server\130\Tools\Binn\;C:\Program Files (x86)\Microsoft Visual Studio 14.0\VC\bin;C:\Program Files (x86)\STMicroelectronics\STM32 ST-LINK Utility\ST-LINK Utility;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0;;C:\Program Files\OpenSSL-Win64\bin;C:\Users\Admin\AppData\Local\Microsoft\WindowsApps;C:\Users\Admin\AppData\Local\Programs\Python\Python310;E:\Qt\;d:\Backup\cursor\resources\app\bin;C:\Program Files\Microsoft VS Code\bin;C:\Program Files\OpenSSL-Win64\bin;C:\Users\Admin\AppData\Local\Microsoft\WindowsApps;C:\Users\Admin\AppData\Local\Programs\Python\Python310;E:\Qt\Qt5.14.2\Tools\QtCreator\bin;C:\Program Files (x86)\Microsoft Visual Studio 14.0\VC\bin;;%DevEco Studio%
SET ARMCC5_ASMOPT=--diag_suppress=9931
SET ARMCC5_CCOPT=--diag_suppress=9931
SET ARMCC5_LINKOPT=--diag_suppress=9931
SET CPU_TYPE=APM32F030C8
SET CPU_VENDOR=Geehy
SET UV2_TARGET=MM32F0020
SET CPU_CLOCK=0x00B71B00
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\main.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\common.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\ymodem.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\menu.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\bsp_usart.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\bsp_flash.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\system_mm32f0020.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmAsm" --Via ".\out\apm32f030\startup_mm32f0020_keil._ia"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_adc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_crc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_dbg.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_exti.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_flash.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_gpio.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_i2c.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_iwdg.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_misc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_pwr.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_rcc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_spi.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_tim.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_uart.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_uid.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_ver.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\out\apm32f030\hal_wwdg.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmLink" --Via ".\Out\APM32F030\IAP_BootLoader-MM32.lnp"
"C:\Keil_v5\ARM\ARMCC\Bin\fromelf.exe" ".\Out\APM32F030\IAP_BootLoader-MM32.axf" --i32combined --output ".\Out\APM32F030\IAP_BootLoader-MM32.hex"
