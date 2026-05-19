#include "updater/ProcessWatcher.h"

#include <QtConcurrent>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

ProcessWatcher::ProcessWatcher(QObject* parent)
    : QObject(parent)
{
}

void ProcessWatcher::waitForProcess(qint64 pid, int timeoutMs)
{
    if (pid <= 0) {
        emit watchFailed(QStringLiteral("Invalid browser PID."));
        return;
    }

    QtConcurrent::run([this, pid, timeoutMs]() {
#ifdef Q_OS_WIN
        HANDLE handle = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
        if (!handle) {
            emit processExited();
            return;
        }

        const DWORD result = WaitForSingleObject(handle, static_cast<DWORD>(timeoutMs));
        CloseHandle(handle);

        if (result == WAIT_OBJECT_0) {
            emit processExited();
        } else if (result == WAIT_TIMEOUT) {
            emit waitTimedOut();
        } else {
            emit watchFailed(QStringLiteral("WaitForSingleObject failed for PID %1.").arg(pid));
        }
#else
        Q_UNUSED(timeoutMs)
        emit watchFailed(QStringLiteral("Process watching is only implemented on Windows."));
#endif
    });
}
