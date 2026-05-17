#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <fstream>

using namespace std;

HANDLE semaphoreHandle;
HANDLE eventHandle;
CRITICAL_SECTION cs;

HANDLE fileMapping;
HANDLE fileHandle;
int* sharedMemory;

DWORD WINAPI PositiveThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = 1; i <= 500; i++)
    {
        cout << i << endl;
        sharedMemory[i] = i;
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

DWORD WINAPI NegativeThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = -1; i >= -500; i--)
    {
        cout << i << endl;
        sharedMemory[500 + (-i)] = i;
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

DWORD WINAPI PositiveEventThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = 1; i <= 500; i++)
    {
        WaitForSingleObject(eventHandle, INFINITE);
        cout << i << endl;
        sharedMemory[i] = i;
        ResetEvent(eventHandle);
        SetEvent(eventHandle);
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

DWORD WINAPI NegativeEventThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = -1; i >= -500; i--)
    {
        WaitForSingleObject(eventHandle, INFINITE);
        cout << i << endl;
        sharedMemory[500 + (-i)] = i;
        ResetEvent(eventHandle);
        SetEvent(eventHandle);
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

DWORD WINAPI PositiveCSThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = 1; i <= 500; i++)
    {
        EnterCriticalSection(&cs);
        cout << i << endl;
        sharedMemory[i] = i;
        LeaveCriticalSection(&cs);
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

DWORD WINAPI NegativeCSThread(LPVOID)
{
    WaitForSingleObject(semaphoreHandle, INFINITE);

    for (int i = -1; i >= -500; i--)
    {
        EnterCriticalSection(&cs);
        cout << i << endl;
        sharedMemory[500 + (-i)] = i;
        LeaveCriticalSection(&cs);
        Sleep(5);
    }

    ReleaseSemaphore(semaphoreHandle, 1, NULL);
    return 0;
}

int main()
{
    semaphoreHandle = CreateSemaphore(NULL, 2, 2, NULL);
    if (!semaphoreHandle) { cout << "Semaphore error: " << GetLastError() << endl; }

    eventHandle = CreateEvent(NULL, TRUE, TRUE, NULL);
    if (!eventHandle) { cout << "Event error: " << GetLastError() << endl; }

    InitializeCriticalSection(&cs);

    fileHandle = CreateFile(L"numbers.dat", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (fileHandle == INVALID_HANDLE_VALUE) { cout << "File error: " << GetLastError() << endl; }

    fileMapping = CreateFileMapping(fileHandle, NULL, PAGE_READWRITE, 0, 4096, NULL);
    if (!fileMapping) { cout << "Mapping error: " << GetLastError() << endl; }

    sharedMemory = (int*)MapViewOfFile(fileMapping, FILE_MAP_ALL_ACCESS, 0, 0, 4096);

    HANDLE threads[6];
    threads[0] = CreateThread(NULL, 0, PositiveThread, NULL, CREATE_SUSPENDED, NULL);
    threads[1] = CreateThread(NULL, 0, NegativeThread, NULL, CREATE_SUSPENDED, NULL);
    threads[2] = CreateThread(NULL, 0, PositiveEventThread, NULL, CREATE_SUSPENDED, NULL);
    threads[3] = CreateThread(NULL, 0, NegativeEventThread, NULL, CREATE_SUSPENDED, NULL);
    threads[4] = CreateThread(NULL, 0, PositiveCSThread, NULL, CREATE_SUSPENDED, NULL);
    threads[5] = CreateThread(NULL, 0, NegativeCSThread, NULL, CREATE_SUSPENDED, NULL);

    SetThreadPriority(threads[0], THREAD_PRIORITY_HIGHEST);
    SetThreadPriority(threads[1], THREAD_PRIORITY_LOWEST);

    for (int i = 0; i < 6; i++) ResumeThread(threads[i]);

    WaitForMultipleObjects(6, threads, TRUE, INFINITE);

    ofstream outFile("numbers.txt");
    for (int i = 0; i < 1000; i++)
        outFile << sharedMemory[i] << "\n";
    outFile.close();

    DeleteCriticalSection(&cs);
    UnmapViewOfFile(sharedMemory);
    CloseHandle(fileMapping);
    CloseHandle(fileHandle);
    CloseHandle(eventHandle);
    CloseHandle(semaphoreHandle);

    cout << "Program finished. Results in numbers.txt" << endl;
    return 0;
}