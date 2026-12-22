// SPDX-License-Identifier: GPL-2.0-or-later
// Tells whether Windows keeps the given program from writing to drives. windows.yml compares the
// answer to the state it set with the tools of Windows.
#include "writepermission.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream(stdout) << (windowsBlocksWriting(app.arguments().value(1)) ? "blocked" : "free") << "\n";
    return 0;
}
