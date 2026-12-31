#pragma once

// "Start with Windows", as a logon scheduled task.
//
// A task and not a Run entry, because the binary is RequireAdministrator and
// Windows drops such an entry at logon rather than prompting for UAC.
//
// Registered through the Task Scheduler API and not schtasks.exe. The command
// line cannot express the settings that matter here, and what it leaves out gets
// defaults meant for maintenance jobs: not started on battery, stopped when the
// charger is pulled, killed after 72 hours, and run below normal priority. Its
// /XML option can, but only by way of a file, which an elevated process would be
// writing where others can reach it.

#ifndef BETTER_MAGNIFIER_LOGON_TASK_H
#define BETTER_MAGNIFIER_LOGON_TASK_H

#include <string>
#include <string_view>

namespace BetterMagnifier {

// The task definition. Pure, for the self-check. userId is a SID string.
std::wstring BuildLogonTaskXml(std::wstring_view exePath, std::wstring_view userId);

// Create or replace the task for the current user and this executable. Needs
// COM on the calling thread. validateOnly asks Windows to check the definition
// and registers nothing.
bool RegisterLogonTask(bool validateOnly = false);

// Remove it. A task that is not there counts as removed.
bool RemoveLogonTask();

#ifdef _DEBUG
void LogonTaskSelfCheck();
#endif

} // namespace BetterMagnifier

#endif // BETTER_MAGNIFIER_LOGON_TASK_H
