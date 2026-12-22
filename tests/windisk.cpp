// SPDX-License-Identifier: GPL-2.0-or-later
// A drive that refuses a request must never end the process: the user would see the write stop
// without a reason. No drive is touched, every request goes to a handle that is not one.

#include <libwindisk/windisk.h>

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    // without a log file, as when Windows keeps the helper out of Documents
    WinDiskManagement disks(nullptr);
    const bool refused = !disks.disableIOBoundaryChecks(INVALID_HANDLE_VALUE) && !disks.unlockDrive(INVALID_HANDLE_VALUE)
        && !disks.refreshPartitionLayout(INVALID_HANDLE_VALUE) && !disks.unmountVolume(INVALID_HANDLE_VALUE);
    out << (refused ? "ok" : "a request to an invalid handle was reported as done") << "\n";
    return refused ? 0 : 1;
}
