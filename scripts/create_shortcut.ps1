$ws = New-Object -ComObject WScript.Shell
$s = $ws.CreateShortcut('C:\Users\ny.DESKTOP-HAAC9QE\Desktop\Wnkl.lnk')
$s.TargetPath = 'C:\Users\ny.DESKTOP-HAAC9QE\Desktop\Wnkl\Wnkl.exe'
$s.WorkingDirectory = 'C:\Users\ny.DESKTOP-HAAC9QE\Desktop\Wnkl'
$s.IconLocation = 'C:\Users\ny.DESKTOP-HAAC9QE\Desktop\Wnkl\Wnkl.exe,0'
$s.Save()
Write-Host "Desktop shortcut created successfully at C:\Users\ny.DESKTOP-HAAC9QE\Desktop\Wnkl.lnk"
