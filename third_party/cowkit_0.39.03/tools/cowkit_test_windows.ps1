# cowkit_test_windows.ps1 -- CowKit (in the package from 0.16.9: tools\cowkit_test_windows.ps1): unpack, build and test on Windows in one go, and say at the end
# what passed and what did not (requested by Forrest Cowcat, 2026-12-01).
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
#
# Run it (a plain PowerShell window; nothing else needs to be set up first):
#   powershell -NoProfile -ExecutionPolicy Bypass -File $env:USERPROFILE\Documents\Downloads\cowkit_test_windows.ps1
# It takes the newest cowkit_*.tar.gz in the Downloads folder (or -Package <file>), unpacks it into
# C:\dev (an old folder of the same version is left as it is; only its build folder is made anew),
# builds it with MSVC and Qt, runs every test program and compares every number with what this
# version should give.  Everything goes into C:\dev\logs\cowkit-<version>-*.log; the last file,
# cowkit-<version>-summary.log, is the table printed at the end (send that, and the logs of
# anything that failed).  Warnings are counted, never hidden.  The exit code is the number of
# checks that failed.
#   -NoBuild   run the tests again on the build that is there (no unpacking, no building)
# Works with Windows PowerShell 5.1 (the one Windows has) and PowerShell 7.

param(
   [string]$Package = "",
   [string]$Downloads = "$env:USERPROFILE\Documents\Downloads",
   [string]$Work = "C:\dev",
   [string]$Qt = "C:\Qt\6.12.0\msvc2022_64",
   [string]$VsDevShell = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\Launch-VsDevShell.ps1",
   [switch]$NoBuild
)

$ErrorActionPreference = "Continue"
$onWindows = ($env:OS -eq "Windows_NT")
try { [Console]::OutputEncoding = [Text.UTF8Encoding]::new() } catch { }

# ---- what each version should give (one entry per version; the script refuses an unknown one,
# so that a number is never compared with the wrong expectation)
$expected = @{
   "0.16.8" = @{
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
   }
   "0.16.9" = @{
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.10" = @{
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.11" = @{   # the same as 0.16.10 (only deploy_linux.sh changed)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.12" = @{   # the same as 0.16.10 (only deploy_linux.sh changed)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.13" = @{   # the same as 0.16.10 (only the Linux deploy test changed)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.15" = @{   # the same as 0.16.13 with MSVC and Qt 6 (xpthunk is MinGW-only; win7_qt is Qt 5 only)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.16.16" = @{   # the same as 0.16.15 (xpthunk's MSVC form is off by default; build it with cowkit_win32\xpthunk\msvc\build_msvc.bat)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 13
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.1" = @{   # 0.16.16 merged into the main line 0.23.0: cowkit_juce_qt has 16 classes (main line 0.17.0 - 0.23.0)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.2" = @{   # the same as 0.23.1 (only xpthunk's MSVC form changed; build it with cowkit_win32\xpthunk\msvc\build_msvc.bat)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.3" = @{   # the same as 0.23.1 (0.23.3: three checks of xpthunk_qt6_test corrected) (only xpthunk's MSVC form changed; build it with cowkit_win32\xpthunk\msvc\build_msvc.bat)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.4" = @{   # the same as 0.23.1 (0.23.3 / 0.23.4: xpthunk tests corrected) (only xpthunk's MSVC form changed; build it with cowkit_win32\xpthunk\msvc\build_msvc.bat)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.5" = @{   # the same as 0.23.1 (0.23.5: xpthunk + D3D12SerializeVersionedRootSignature) (only xpthunk's MSVC form changed; build it with cowkit_win32\xpthunk\msvc\build_msvc.bat)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.6" = @{   # 0.23.5 + cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.7" = @{   # the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.8" = @{   # the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.9" = @{   # the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.23.10" = @{   # the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 8
         "cowkit_juce_qt_tests"   = 16
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.0" = @{   # 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.1" = @{   # 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.2" = @{   # 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.3" = @{   # 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.4" = @{   # 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.39.03" = @{   # 0.39.03: the same as 0.39.02 -- the same as 0.39.01 (cowkit_winapi is not built on Windows; this list was cut short in 0.39.01) -- 0.39.00: the same as 0.38.00 (forward declarations of Qt classes inside QT_BEGIN_NAMESPACE) -- 0.38.00: the trunk (0.37.46.00) + the Vital line (0.37.2 - 0.37.5); 13 originals classes, as on Linux
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 13
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.39.02" = @{   # 0.39.02: the same as 0.39.01 (cowkit_winapi is not built on Windows; this list was cut short in 0.39.01) -- 0.39.00: the same as 0.38.00 (forward declarations of Qt classes inside QT_BEGIN_NAMESPACE) -- 0.38.00: the trunk (0.37.46.00) + the Vital line (0.37.2 - 0.37.5); 13 originals classes, as on Linux
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 13
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.39.01" = @{   # 0.39.01: the same as 0.39.00 -- 0.39.00: the same as 0.38.00 (forward declarations of Qt classes inside QT_BEGIN_NAMESPACE) -- 0.38.00: the trunk (0.37.46.00) + the Vital line (0.37.2 - 0.37.5); 13 originals classes, as on Linux
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 13
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.39.00" = @{   # 0.39.00: the same as 0.38.00 (forward declarations of Qt classes inside QT_BEGIN_NAMESPACE) -- 0.38.00: the trunk (0.37.46.00) + the Vital line (0.37.2 - 0.37.5); 13 originals classes, as on Linux
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 13
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.5" = @{   # 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.6" = @{   # 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.7" = @{   # 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.8" = @{   # 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.9" = @{   # 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.23" = @{   # 0.37.23: the same as 0.37.22 (0.37.23: CMake AUTORCC only with Qt) -- 0.37.22: the same as 0.37.21 (0.37.22: GDI tile/stipple + clip mask, settings ini path; only with COWKIT_X11) -- 0.37.21: the same as 0.37.20 (0.37.21: MSVC warning fixes, Win32 frame position; only with COWKIT_X11) -- 0.37.20: the same as 0.37.19 (0.37.20: QT backend run-time fallback; only with COWKIT_X11) -- 0.37.19: the same as 0.37.18 (0.37.19: Win32RHI Direct3D 12 backend; only with COWKIT_X11) -- 0.37.18: the same as 0.37.17 (0.37.18: Win32RHI -- win32rhi/, Direct3D 11 presenting for cowkit_x11's WIN32 backend; only with COWKIT_X11) -- 0.37.17: the same as 0.37.16 (0.37.17: cowkit_x11 text by the X fonts' own bitmaps, COWKIT_X11_WIN32_DRAW=GDI with no Qt, xfonttest; only with COWKIT_X11) -- 0.37.16: the same as 0.37.15 (0.37.16: cowkit_x11 core/mi + miarc.c -- wide arcs; the backend's own shape calls removed, only with COWKIT_X11) -- 0.37.15: the same as 0.37.14 (0.37.15: cowkit_x11 core/mi -- the X server's wide-line and arc rasterizers, only with COWKIT_X11) -- 0.37.14: the same as 0.37.13 (0.37.14: cowkit_x11 GDI fills / copies complete, QPainter stipple fix, xfilltest, only with COWKIT_X11) -- 0.37.13: the same as 0.37.12 (0.37.13: COWKIT_X11_WIN32_DRAW value renamed, only with COWKIT_X11) -- 0.37.12: the same as 0.37.11 (0.37.12: cowkit_x11 GDI drawing for the WIN32 backend, only with COWKIT_X11) -- 0.37.11: the same as 0.37.10 (0.37.11: cowkit_x11 split into window / drawing halves + the Win32 window half, only with COWKIT_X11) -- 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.14" = @{   # 0.37.14: the same as 0.37.13 (0.37.14: cowkit_x11 GDI fills / copies complete, QPainter stipple fix, xfilltest, only with COWKIT_X11) -- 0.37.13: the same as 0.37.12 (0.37.13: COWKIT_X11_WIN32_DRAW value renamed, only with COWKIT_X11) -- 0.37.12: the same as 0.37.11 (0.37.12: cowkit_x11 GDI drawing for the WIN32 backend, only with COWKIT_X11) -- 0.37.11: the same as 0.37.10 (0.37.11: cowkit_x11 split into window / drawing halves + the Win32 window half, only with COWKIT_X11) -- 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.13" = @{   # 0.37.13: the same as 0.37.12 (0.37.13: COWKIT_X11_WIN32_DRAW value renamed, only with COWKIT_X11) -- 0.37.12: the same as 0.37.11 (0.37.12: cowkit_x11 GDI drawing for the WIN32 backend, only with COWKIT_X11) -- 0.37.11: the same as 0.37.10 (0.37.11: cowkit_x11 split into window / drawing halves + the Win32 window half, only with COWKIT_X11) -- 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.12" = @{   # 0.37.12: the same as 0.37.11 (0.37.12: cowkit_x11 GDI drawing for the WIN32 backend, only with COWKIT_X11) -- 0.37.11: the same as 0.37.10 (0.37.11: cowkit_x11 split into window / drawing halves + the Win32 window half, only with COWKIT_X11) -- 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.11" = @{   # 0.37.11: the same as 0.37.10 (0.37.11: cowkit_x11 split into window / drawing halves + the Win32 window half, only with COWKIT_X11) -- 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
   "0.37.10" = @{   # 0.37.10: the same as 0.37.9 (0.37.10: cowkit_x11 saved presenter choice, only with COWKIT_X11) -- 0.37.9: the same as 0.37.8 (0.37.9: the POSIX prelude maps stat / fstat to _stat64 / _fstat64, only with the prelude) -- 0.37.8: the same as 0.37.7 (0.37.8: Qt-header C4702 in rhipresent_qt.cpp, only with COWKIT_X11 and RHI) -- 0.37.7: the same as 0.37.6 (0.37.7: cowkit_x11 QRhi presenter, only with COWKIT_X11) -- 0.37.6: the same as 0.37.5 (0.37.6: a C4456 in x3btest.c, only with COWKIT_X11) -- 0.37.5: the same as 0.37.4 (0.37.5: cowkit_x11 test hook, only with COWKIT_X11) -- 0.37.4: the same as 0.37.3 -- the default build is unchanged: CowKit's CMake now builds cowkit_x11 and cowkit_posix/prelude, but only with -DCOWKIT_X11=ON (+ COWKIT_X11_LIBX11_DIR) or -DCOWKIT_POSIX_PRELUDE=ON, both OFF by default; that build is tested separately (README, "cowkit_x11 单独编") -- 0.37.3: the same as 0.37.2 (0.37.3: cowkit_posix/prelude links again -- cowkit_getenv / cowkit_strerror out of an anonymous namespace; strdup C4005; still not built by CowKit's own CMake) -- 0.37.2: the same as 0.37.1 -- cowkit_x11 and cowkit_posix/prelude (from the Consed Motif line) are added as sources but CowKit's own CMake does not build them yet (the Consed Motif tree builds them, with its patched libX11) -- 0.37.1: the same as 0.37.0 (0.37.1: no D9025 on the exception flags; servicepack by default only with cowkit_win32) -- 0.37.0: the Consed line (0.23.10) merged into the Vital line (0.36.7): the Vital line's juce tests (10 / 25, with the sound-card and zip classes); the rest as 0.23.10 -- 0.23.10: the same as 0.23.9 (0.23.10: xpthunk + PdhAddEnglishCounterW, xpthunk_pdh.cpp) -- 0.23.9: the same as 0.23.8 (0.23.9: two test fixes in xpthunk_qt6_test_win8.cpp / versionhelpers_sp_entry_test.cpp, nothing else) -- 0.23.8: the same as 0.23.7 (0.23.8: xpthunk + bcrypt / ncrypt (14), GetLocaleInfoEx, CreateSymbolicLinkW) -- 0.23.7: the same as 0.23.6 (0.23.7: xpthunk + CreateFile2, CopyFile2, D3D12CreateDevice, D3D12GetDebugInterface; build_msvc.bat for those) -- 0.23.6: cowkit_win32_servicepack (versionhelpers_sp: the service-pack check at the entry point; its two entry test programs are built too, run them by hand or with ctest)
      # pattern -> how many times it is in the build log (-1 for the configure log: see below)
      BuildLog = [ordered]@{
         "warning (C|LNK|D)\d"     = 0   # warnings
         "error (C|LNK)\d|fatal error" = 0   # errors
         "rhiHdr_qt\.cpp"          = 1   # the HDR window was built
         "win11_qt\.cpp"           = 1   # the Windows 11 look was built
         "MusicSlotWidget_qt\.cpp" = 1   # the slots were built
         "shlobj_qt\.cpp"          = 1   # cowkit_win32 was built
         "versionhelpers_sp\.cpp"  = 1   # cowkit_win32_servicepack was built (0.23.6)
      }
      ConfigureLog = [ordered]@{
         "WidgetTreeInputQt left out" = 0   # WidgetTreeInputQt was built
      }
      # test program -> number of test classes; every class must end "0 failed"
      Tests = [ordered]@{
         "cowkit_juce_tests"      = 10
         "cowkit_juce_qt_tests"   = 25
         "cowkit_originals_tests" = 12
         "cowkit_motif_tests"     = 11
         "cowkit_posix_tests"     = 3
         "cowkit_win32_tests"     = 1
      }
      # these run on the real "windows" platform (they open real windows), the rest offscreen
      RealWindows = @("cowkit_win32_tests")
      # PowerShell test scripts (tree-relative path) -> they must end "0 failed"
      Scripts = [ordered]@{
         "deploy_msvc_test" = "cowkit_originals\tests\deploy_msvc_test.ps1"
      }
   }
}

# ---- results
$results = New-Object System.Collections.Generic.List[object]
function Add-Result([string]$what, $want, $got, [string]$log) {
   $ok = ("$want" -eq "$got")
   $results.Add([pscustomobject]@{ Check = $what; Expected = "$want"; Got = "$got"; OK = $(if ($ok) { "ok" } else { "FAILED" }); Log = $log })
}
function Count-Pattern([string]$file, [string]$pattern) {
   if (-not (Test-Path $file)) { return "no log" }
   return @(Select-String -Path $file -Pattern $pattern).Count
}
# runs a command line through cmd (so that stderr goes into the log as plain lines, not as
# PowerShell errors), shows it and writes it to the log; returns the exit code.  The whole line is
# put in one more pair of quotes: cmd /c takes off the first and the last quote when the line
# starts with one (a program path in quotes).
function Run-Logged([string]$commandLine, [string]$log) {
   Write-Host ">> $commandLine" -ForegroundColor Cyan
   if ($onWindows) { cmd /c "`"$commandLine 2>&1`"" | Tee-Object -FilePath $log | Out-Host }
   else { bash -c "$commandLine 2>&1" | Tee-Object -FilePath $log | Out-Host }
   return $LASTEXITCODE
}

# ---- the package and its version
if ($NoBuild) {
   if ($Package -eq "") {
      $dir = Get-ChildItem -Directory (Join-Path $Work "cowkit_*") -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
      if (-not $dir) { Write-Host "No cowkit_* folder in $Work." -ForegroundColor Red; exit 1 }
      $Package = $dir.Name + ".tar.gz"
   }
} elseif ($Package -eq "") {
   $newest = Get-ChildItem (Join-Path $Downloads "cowkit_*.tar.gz") -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
   if (-not $newest) { Write-Host "No cowkit_*.tar.gz in $Downloads." -ForegroundColor Red; exit 1 }
   $Package = $newest.FullName
}
if ((Split-Path $Package -Leaf) -notmatch '^cowkit_(\d+\.\d+\.\d+)\.tar\.gz$') {
   Write-Host "Not a CowKit package name: $Package" -ForegroundColor Red; exit 1
}
$version = $Matches[1]
if (-not $expected.ContainsKey($version)) {
   Write-Host "This script knows the numbers of CowKit $($expected.Keys -join ', '), not of $version. Use the script that came with $version (tools\cowkit_test_windows.ps1 in its folder)." -ForegroundColor Red
   exit 1
}
$want = $expected[$version]
$tree = Join-Path $Work "cowkit_$version"
$logs = Join-Path $Work "logs"
New-Item -ItemType Directory -Force $logs | Out-Null
function LogFile([string]$name) { return (Join-Path $logs "cowkit-$version-$name.log") }
Write-Host "CowKit $version -- $tree" -ForegroundColor Green

# ---- the compiler and Qt
if ($onWindows) {
   if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
      if (-not (Test-Path $VsDevShell)) { Write-Host "Visual Studio's Launch-VsDevShell.ps1 is not at $VsDevShell (-VsDevShell <path>)." -ForegroundColor Red; exit 1 }
      & $VsDevShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
   }
   $env:Path = ($env:Path -split ';' | Where-Object { $_ -notmatch 'msys64|mingw|cygwin' }) -join ';'
   if (-not (Test-Path (Join-Path $Qt "bin\Qt6Core.dll"))) { Write-Host "No Qt at $Qt (-Qt <path>)." -ForegroundColor Red; exit 1 }
}

# ---- unpack, configure, build
if (-not $NoBuild) {
   if (Test-Path $tree) {
      Write-Host "$tree is there already: kept; only its build folder is made anew." -ForegroundColor Yellow
   } else {
      $copy = Join-Path $Work (Split-Path $Package -Leaf)
      if ((Resolve-Path $Package).Path -ne $copy) { Copy-Item $Package $copy -Force }
      tar -xzf $copy -C $Work
      if (-not (Test-Path $tree)) { Write-Host "Unpacking $copy did not give $tree." -ForegroundColor Red; exit 1 }
   }
   $build = Join-Path $tree "build"
   if (Test-Path $build) { Remove-Item -Recurse -Force $build }
   $ignore = "C:/msys64;C:/msys64/mingw64;C:/msys64/ucrt64;C:/msys64/usr"
   $rc = Run-Logged "cmake -S `"$tree`" -B `"$build`" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=`"$Qt`" `"-DCMAKE_IGNORE_PREFIX_PATH=$ignore`"" (LogFile "configure")
   Add-Result "configure exit code" 0 $rc (LogFile "configure")
   $rc = Run-Logged "cmake --build `"$build`"" (LogFile "build")
   Add-Result "build exit code" 0 $rc (LogFile "build")
}
$build = Join-Path $tree "build"
foreach ($p in $want.BuildLog.Keys) { Add-Result "build log: $p" $want.BuildLog[$p] (Count-Pattern (LogFile "build") $p) (LogFile "build") }
foreach ($p in $want.ConfigureLog.Keys) { Add-Result "configure log: $p" $want.ConfigureLog[$p] (Count-Pattern (LogFile "configure") $p) (LogFile "configure") }

# ---- the tests
if ($onWindows) { $env:Path = "$(Join-Path $Qt 'bin');$env:Path" }
foreach ($t in $want.Tests.Keys) {
   $log = LogFile ($t -replace '^cowkit_', '' -replace '_tests$', '-tests' -replace '_', '-')
   $exe = Join-Path $build $(if ($onWindows) { "$t.exe" } else { $t })
   if (-not (Test-Path $exe)) { Add-Result "$t built" "yes" "no" ""; continue }
   if ($want.RealWindows -contains $t) {
      Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue
      Write-Host "$t opens real windows for a moment: don't touch the mouse or the keyboard." -ForegroundColor Yellow
   } else { $env:QT_QPA_PLATFORM = "offscreen" }
   $rc = Run-Logged "`"$exe`"" $log
   $classes = @(Select-String -Path $log -Pattern '^Totals: ').Count
   $clean = @(Select-String -Path $log -Pattern '^Totals: \d+ passed, 0 failed').Count
   $failedItems = @(Select-String -Path $log -Pattern '^FAIL!').Count
   Add-Result "$t exit code" 0 $rc $log
   Add-Result "$t classes" $want.Tests[$t] $classes $log
   Add-Result "$t classes with 0 failed" $want.Tests[$t] $clean $log
   Add-Result "$t FAIL! lines" 0 $failedItems $log
}
Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue
if ($want.ContainsKey('Scripts')) {
   foreach ($t in $want.Scripts.Keys) {
      $log = LogFile ($t -replace '_', '-')
      $ps = $(if ($onWindows) { 'powershell' } else { 'pwsh' })
      $rc = Run-Logged "$ps -NoProfile -ExecutionPolicy Bypass -File `"$(Join-Path $tree $want.Scripts[$t])`" `"$tree`"" $log
      Add-Result "$t exit code" 0 $rc $log
      Add-Result "$t 0 failed" 1 (@(Select-String -Path $log -Pattern '^Totals: \d+ passed, 0 failed').Count) $log
   }
}

# ---- the summary
$failed = @($results | Where-Object { $_.OK -ne "ok" }).Count
$summary = LogFile "summary"
$head = @(
   "CowKit $version test on $env:COMPUTERNAME, $(Get-Date -Format 'yyyy-MM-dd HH:mm')",
   "Windows: $([Environment]::OSVersion.VersionString)",
   "Qt: $Qt",
   "Compiler: $(if ($onWindows) { (cmd /c 'cl 2>&1' | Select-Object -First 1) } else { 'n/a' })",
   ""
)
$table = $results | Format-Table Check, Expected, Got, OK -AutoSize | Out-String -Width 200
$verdict = $(if ($failed -eq 0) { "ALL PASSED ($($results.Count) checks)" } else { "$failed of $($results.Count) checks FAILED -- see the logs named above" })
($head + $table + $verdict) | Out-File -FilePath $summary -Encoding utf8
$results | Format-Table Check, Expected, Got, OK -AutoSize | Out-String -Width 200 | Write-Host
if ($failed -eq 0) { Write-Host $verdict -ForegroundColor Green } else {
   Write-Host $verdict -ForegroundColor Red
   $results | Where-Object { $_.OK -ne "ok" -and $_.Log } | ForEach-Object { Write-Host "  $($_.Check): $($_.Log)" -ForegroundColor Red }
}
Write-Host "Summary: $summary"
exit $failed
