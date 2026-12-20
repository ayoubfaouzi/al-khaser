#include "pch.h"


/*
Check against kvm registry keys
*/
VOID kvm_reg_keys()
{
	/* Array of strings of blacklisted registry keys */
	const TCHAR* szKeys[] = {
		_T("SYSTEM\\ControlSet001\\Services\\vioscsi"),
		_T("SYSTEM\\ControlSet001\\Services\\viostor"),
		_T("SYSTEM\\ControlSet001\\Services\\VirtIO-FS Service"),
		_T("SYSTEM\\ControlSet001\\Services\\VirtioSerial"),
		_T("SYSTEM\\ControlSet001\\Services\\BALLOON"),
		_T("SYSTEM\\ControlSet001\\Services\\BalloonService"),
		_T("SYSTEM\\ControlSet001\\Services\\netkvm"),
		_T("SYSTEM\\CurrentControlSet\\Enum\\PCI\\VEN_1AF4*"),
	};

	WORD dwlength = sizeof(szKeys) / sizeof(szKeys[0]);

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szKeys[i]);
		if (Is_RegKeyExists(HKEY_LOCAL_MACHINE, szKeys[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}

/*
Check against kvm blacklisted files
*/
VOID kvm_files()
{
	/* Array of strings of blacklisted paths */
	const TCHAR* szPaths[] = {
		_T("System32\\drivers\\balloon.sys"), 
		_T("System32\\drivers\\netkvm.sys"),
		_T("System32\\drivers\\pvpanic.sys"),
		_T("System32\\drivers\\viofs.sys"),
		_T("System32\\drivers\\viogpudo.sys"),
		_T("System32\\drivers\\vioinput.sys"),
		_T("System32\\drivers\\viorng.sys"),
		_T("System32\\drivers\\vioscsi.sys"),
		_T("System32\\drivers\\vioser.sys"),
		_T("System32\\drivers\\viostor.sys"),
	
	};

	/* Getting Windows Directory */
	WORD dwlength = sizeof(szPaths) / sizeof(szPaths[0]);
	TCHAR szWinDir[MAX_PATH] = _T("");
	TCHAR szPath[MAX_PATH] = _T("");
	PVOID OldValue = NULL;

	GetWindowsDirectory(szWinDir, MAX_PATH);

	if (IsWoW64()) {
		Wow64DisableWow64FsRedirection(&OldValue);
	}

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		PathCombine(szPath, szWinDir, szPaths[i]);
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking file %s "), szPath);
		if (is_FileExists(szPath))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}

	if (IsWoW64()) {
		Wow64RevertWow64FsRedirection(&OldValue);
	}
}

/*
Check against kvm blacklisted directories
*/
BOOL kvm_dir()
{
	TCHAR szProgramFile[MAX_PATH];
	TCHAR szPath[MAX_PATH] = _T("");
	TCHAR szTarget[MAX_PATH] = _T("Virtio-Win\\");

	if (IsWoW64())
		ExpandEnvironmentStrings(_T("%ProgramW6432%"), szProgramFile, ARRAYSIZE(szProgramFile));
	else
		SHGetSpecialFolderPath(NULL, szProgramFile, CSIDL_PROGRAM_FILES, FALSE);

	PathCombine(szPath, szProgramFile, szTarget);
	return is_DirectoryExists(szPath);
}

/*
Check the number of ASIDs in the SVM features leaf (CPUID 0x8000000A EBX) on AMD CPUs.
Real AMD CPUs report 8, 64, 32768 or 65536 ASIDs, while QEMU hard-codes 16
whenever it exposes SVM (nested virtualization) to a guest.
*/
BOOL kvm_cpuid_svm_asids()
{
	INT CPUInfo[4] = { -1 };

	/* "AuthenticAMD" */
	__cpuid(CPUInfo, 0);
	if (CPUInfo[1] != 0x68747541 || CPUInfo[3] != 0x69746E65 || CPUInfo[2] != 0x444D4163)
		return FALSE;

	__cpuid(CPUInfo, 0x80000000);
	if ((UINT)CPUInfo[0] < 0x8000000A)
		return FALSE;

	/* SVM support in CPUID 0x80000001 ECX bit 2 */
	__cpuid(CPUInfo, 0x80000001);
	if (!(CPUInfo[2] & (1 << 2)))
		return FALSE;

	__cpuid(CPUInfo, 0x8000000A);
	return CPUInfo[1] == 16;
}
