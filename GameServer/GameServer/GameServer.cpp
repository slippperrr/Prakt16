#include <iostream>
#include <Windows.h>
using namespace std;

// Босс
struct Boss
{
	long long health = 2200000;
	int resist = 44;
	int damage = 73843;
	int specialDamage = 150000;
	int attackCooldown = 5;
	int specialCooldown = 10;
};

// Игрок
struct Player
{
	long long health = 500000;
	int damage = 12000;
	int specialDamage = 30000;
	int attackCooldown = 2;
	int specialCooldown = 5;
	int defense = 20;
	int dodgeChance = 15;
	char name[64];
};

Boss boss;
Player players[10];

int playersCount = 0;

long long totalDamage[10] = {};

int lastHitIndex = -1;
int result = 0;

int playerNumbers[10];

HANDLE startEvent;
HANDLE pauseEvent;
HANDLE stopEvent;
HANDLE bossSpecialEvent;
HANDLE hitEvent[10];
HANDLE specialEvent[10];

HANDLE dataMutex;


// Разделитель
void PrintLine()
{
	cout << "------------------------------------------" << endl;
}


// Проверка окончания боя
void CheckEnd()
{
	WaitForSingleObject(dataMutex, INFINITE);

	int alive = 0;

	for (int i = 0; i < playersCount; i++)
	{
		if (players[i].health > 0)
			alive++;
	}

	if (boss.health <= 0 && result == 0)
	{
		result = 1;
		ReleaseMutex(dataMutex);

		SetEvent(stopEvent);
		return;
	}

	if (alive == 0 && result == 0)
	{
		result = 2;
		ReleaseMutex(dataMutex);

		SetEvent(stopEvent);
		return;
	}

	ReleaseMutex(dataMutex);
}


// Ожидание одной секунды с учётом паузы
bool WaitSecond()
{
	for (int i = 0; i < 10; i++)
	{
		HANDLE events[2] = { stopEvent, pauseEvent };

		DWORD wait = WaitForMultipleObjects(2, events, FALSE, INFINITE);

		if (wait == WAIT_OBJECT_0)
			return false;

		if (wait == WAIT_OBJECT_0 + 1)
			Sleep(100);
	}

	return true;
}


// Поток игрока
DWORD WINAPI PlayerThread(LPVOID param)
{
	int number = *(int*)param;

	int attackTimer = 0;
	int specialTimer = 0;

	WaitForSingleObject(startEvent, INFINITE);

	while (WaitForSingleObject(stopEvent, 0) != WAIT_OBJECT_0)
	{
		if (!WaitSecond())
			break;

		if (players[number].health <= 0 || boss.health <= 0)
			break;

		attackTimer++;
		specialTimer++;

		// Обычная атака босса
		if (WaitForSingleObject(hitEvent[number], 0) == WAIT_OBJECT_0)
		{
			WaitForSingleObject(dataMutex, INFINITE);

			int damage = boss.damage *
				(100 - players[number].defense) / 100;

			bool dodge = rand() % 100 <
				players[number].dodgeChance;

			if (!dodge && players[number].health > 0)
				players[number].health -= damage;

			ReleaseMutex(dataMutex);

			if (dodge)
			{
				cout << players[number].name
					<< " уклонился от атаки босса!" << endl;
			}
			else
			{
				cout << "Босс атаковал " << players[number].name
					<< ". Урон: " << damage << endl;
			}

			CheckEnd();
		}

		// Специальная атака босса
		if (WaitForSingleObject(specialEvent[number], 0) == WAIT_OBJECT_0)
		{
			WaitForSingleObject(dataMutex, INFINITE);

			int damage = boss.specialDamage *
				(100 - players[number].defense) / 100;

			if (players[number].health > 0)
				players[number].health -= damage;

			ReleaseMutex(dataMutex);

			cout << "Босс использовал специальную атаку против "
				<< players[number].name
				<< ". Урон: " << damage << endl;

			CheckEnd();
		}

		if (players[number].health <= 0)
		{
			cout << players[number].name << " погиб!" << endl;

			CheckEnd();
			break;
		}

		// Обычная атака игрока
		if (attackTimer >= players[number].attackCooldown)
		{
			attackTimer = 0;

			int damage = players[number].damage *
				(100 - boss.resist) / 100;

			WaitForSingleObject(dataMutex, INFINITE);

			if (boss.health > 0 && players[number].health > 0)
			{
				if (damage > boss.health)
					damage = (int)boss.health;

				boss.health -= damage;
				totalDamage[number] += damage;
				lastHitIndex = number;
			}

			long long health = boss.health;

			ReleaseMutex(dataMutex);

			cout << players[number].name
				<< " атакует босса. Урон: " << damage
				<< ". Здоровье босса: " << health << endl;

			CheckEnd();
		}

		// Специальная атака игрока
		if (specialTimer >= players[number].specialCooldown)
		{
			specialTimer = 0;

			int damage = players[number].specialDamage *
				(100 - boss.resist) / 100;

			WaitForSingleObject(dataMutex, INFINITE);

			if (boss.health > 0 && players[number].health > 0)
			{
				if (damage > boss.health)
					damage = (int)boss.health;

				boss.health -= damage;
				totalDamage[number] += damage;
				lastHitIndex = number;
			}

			long long health = boss.health;

			ReleaseMutex(dataMutex);

			cout << players[number].name
				<< " использует специальную атаку! Урон: "
				<< damage << ". Здоровье босса: "
				<< health << endl;

			CheckEnd();
		}
	}

	return 0;
}


// Поток босса
DWORD WINAPI BossThread(LPVOID param)
{
	int attackTimer = 0;
	int specialTimer = 0;

	WaitForSingleObject(startEvent, INFINITE);

	while (WaitForSingleObject(stopEvent, 0) != WAIT_OBJECT_0)
	{
		if (!WaitSecond())
			break;

		attackTimer++;
		specialTimer++;

		// Обычная атака босса
		if (attackTimer >= boss.attackCooldown)
		{
			attackTimer = 0;

			int number = rand() % playersCount;

			if (players[number].health > 0)
			{
				SetEvent(hitEvent[number]);

				cout << "Босс готовит атаку против "
					<< players[number].name << "!" << endl;
			}
		}

		// Специальная атака босса
		if (specialTimer >= boss.specialCooldown)
		{
			specialTimer = 0;

			int number = rand() % playersCount;

			if (players[number].health > 0)
			{
				SetEvent(specialEvent[number]);

				cout << "Босс готовит специальную атаку против "
					<< players[number].name << "!" << endl;
			}
		}
	}

	return 0;
}


// Вывод результатов
void ShowResults()
{
	PrintLine();

	cout << "ИТОГИ СРАЖЕНИЯ" << endl;

	if (result == 1)
	{
		cout << "Босс побеждён!" << endl;
	}
	else if (result == 2)
	{
		cout << "Все игроки погибли!" << endl;
	}
	else
	{
		cout << "Сражение завершено." << endl;
	}

	if (lastHitIndex != -1)
	{
		cout << "Последний удар нанёс: "
			<< players[lastHitIndex].name << endl;
	}

	PrintLine();

	cout << "ТОП-3 ИГРОКОВ ПО УРОНУ" << endl;

	bool selected[10] = {};

	for (int i = 0; i < 3 && i < playersCount; i++)
	{
		int best = -1;

		for (int j = 0; j < playersCount; j++)
		{
			if (!selected[j])
			{
				if (best == -1 ||
					totalDamage[j] > totalDamage[best])
				{
					best = j;
				}
			}
		}

		if (best != -1)
		{
			selected[best] = true;

			cout << i + 1 << ". "
				<< players[best].name
				<< " — " << totalDamage[best]
				<< " урона" << endl;
		}
	}

	PrintLine();

	cout << "Нажмите Enter для завершения..." << endl;
	cin.ignore();
	cin.get();
}


int main()
{
	setlocale(LC_ALL, "Russian");

	dataMutex = CreateMutex(NULL, FALSE, NULL);

	cout << " ИГРОВОЙ СЕРВЕР" << endl;
	cout << "Введите количество игроков (1-10): ";
	cin >> playersCount;

	if (playersCount < 1 || playersCount > 10)
	{
		cout << "Неверное количество игроков!" << endl;
		system("pause");
		return 0;
	}

	for (int i = 0; i < playersCount; i++)
	{
		cout << "Введите имя игрока " << i + 1 << ": ";
		cin >> players[i].name;

		playerNumbers[i] = i;
	}

	// Открытие событий управления
	startEvent = OpenEvent(SYNCHRONIZE, FALSE, L"RaidStart");
	pauseEvent = OpenEvent(SYNCHRONIZE, FALSE, L"RaidPause");
	stopEvent = OpenEvent( SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, L"RaidStop");

	if (startEvent == NULL || pauseEvent == NULL || stopEvent == NULL)
	{
		cout << "Ошибка открытия событий!" << endl;
		cout << "Код ошибки: " << GetLastError() << endl;
		system("pause");
		return 1;
	}

	bossSpecialEvent = CreateEvent(NULL, FALSE, FALSE, L"BossSpecial");

	// Создание событий игроков
	for (int i = 0; i < playersCount; i++)
	{
		wchar_t eventName[64];

		swprintf_s(eventName, L"HitEvent%d", i);
		hitEvent[i] = CreateEvent(NULL, FALSE, FALSE, eventName);

		swprintf_s(eventName, L"SpecialEvent%d", i);
		specialEvent[i] = CreateEvent(NULL, FALSE, FALSE, eventName);
	}

	// Создание потоков
	HANDLE threads[11];

	for (int i = 0; i < playersCount; i++)
	{
		threads[i] = CreateThread(
			NULL, 0, PlayerThread, &playerNumbers[i], 0, NULL
		);
	}

	threads[playersCount] = CreateThread(
		NULL, 0, BossThread, NULL, 0, NULL
	);

	cout << "\nИгроки готовы к сражению!" << endl;
	cout << "Ожидание команды запуска..." << endl;

	// Ожидание завершения сражения
	WaitForSingleObject(stopEvent, INFINITE);

	// Разблокировка потоков
	SetEvent(startEvent);
	SetEvent(pauseEvent);

	// Ожидание завершения потоков
	for (int i = 0; i <= playersCount; i++)
	{
		WaitForSingleObject(threads[i], INFINITE);
		CloseHandle(threads[i]);
	}

	ShowResults();

	// Закрытие событий
	for (int i = 0; i < playersCount; i++)
	{
		CloseHandle(hitEvent[i]);
		CloseHandle(specialEvent[i]);
	}

	CloseHandle(bossSpecialEvent);

	CloseHandle(startEvent);
	CloseHandle(pauseEvent);
	CloseHandle(stopEvent);

	CloseHandle(dataMutex);

	return 0;
}
