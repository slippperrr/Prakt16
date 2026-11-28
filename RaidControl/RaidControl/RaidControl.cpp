#include <iostream>
#include <Windows.h>
using namespace std;

int main()
{
	setlocale(LC_ALL, "Russian");

	HANDLE Start = CreateEvent(NULL, TRUE, FALSE, L"RaidStart");
	HANDLE Pause = CreateEvent(NULL, TRUE, TRUE, L"RaidPause");
	HANDLE Stop = CreateEvent(NULL, TRUE, FALSE, L"RaidStop");

	if (Start == NULL || Pause == NULL || Stop == NULL)
	{
		cout << "Ошибка создания событий!" << endl;
		return 1;
	}

	wchar_t path[] = L"C:\\Users\\dashi\\OneDrive\\Рабочий стол\\Сп\\Prakt16\\GameServer\\x64\\Debug\\GameServer.exe";

	STARTUPINFO si;
	PROCESS_INFORMATION pi;

	ZeroMemory(&si, sizeof(si));
	ZeroMemory(&pi, sizeof(pi));

	si.cb = sizeof(si);

	if (!CreateProcess(path, NULL, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi))
	{
		cout << "Ошибка запуска сервера!" << endl;
		cout << "Код ошибки: " << GetLastError() << endl;
		return 1;
	}

	cout << "Игровой сервер запущен!" << endl;

	int choice;

	do
	{
		cout << "\n1. Старт сражения";
		cout << "\n2. Пауза";
		cout << "\n3. Продолжение";
		cout << "\n4. Завершение";
		cout << "\nВыберите действие: ";

		cin >> choice;

		switch (choice)
		{
		case 1:
			SetEvent(Start);
			cout << "Сражение началось!" << endl;
			break;

		case 2:
			ResetEvent(Pause);
			cout << "Сражение приостановлено!" << endl;
			break;

		case 3:
			SetEvent(Pause);
			cout << "Сражение продолжается!" << endl;
			break;

		case 4:
			SetEvent(Stop);
			SetEvent(Pause);
			cout << "Завершение сражения!" << endl;
			break;

		default:
			cout << "Неверная команда!" << endl;
		}

	} while (choice != 4);

	WaitForSingleObject(pi.hProcess, INFINITE);

	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	CloseHandle(Start);
	CloseHandle(Pause);
	CloseHandle(Stop);

	cout << "\nРейд завершён!" << endl;

	return 0;
}