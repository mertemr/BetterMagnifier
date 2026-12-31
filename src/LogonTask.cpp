#include "pch.h"
#include "LogonTask.h"
#include "Logger.h"

#include <comutil.h>
#include <sddl.h>       // ConvertSidToStringSidW
#include <taskschd.h>

#pragma comment(lib, "taskschd.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "oleaut32.lib")
#ifdef _DEBUG
#pragma comment(lib, "comsuppwd.lib")   // _bstr_t and _variant_t
#else
#pragma comment(lib, "comsuppw.lib")
#endif

namespace BetterMagnifier {
namespace {

constexpr wchar_t kTaskName[] = L"BetterMagnifier";

std::wstring XmlEscape(std::wstring_view text)
{
    std::wstring out;
    out.reserve(text.size());
    for (wchar_t c : text)
    {
        switch (c)
        {
        case L'&': out += L"&amp;"; break;
        case L'<': out += L"&lt;";  break;
        case L'>': out += L"&gt;";  break;
        default:   out += c;        break;
        }
    }
    return out;
}

std::wstring CurrentUserSid()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return {};

    std::wstring sid;
    alignas(TOKEN_USER) BYTE buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]{};
    DWORD size = 0;
    if (GetTokenInformation(token, TokenUser, buffer, sizeof(buffer), &size))
    {
        LPWSTR text = nullptr;
        if (ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer)->User.Sid, &text))
        {
            sid = text;
            LocalFree(text);
        }
    }
    CloseHandle(token);
    return sid;
}

HRESULT OpenRootFolder(ComPtr<ITaskFolder>& folder)
{
    ComPtr<ITaskService> service;
    HRESULT hr = CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&service));
    if (FAILED(hr))
        return hr;

    hr = service->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t());
    if (FAILED(hr))
        return hr;

    return service->GetFolder(_bstr_t(L"\\"), &folder);
}

} // namespace

std::wstring BuildLogonTaskXml(std::wstring_view exePath, std::wstring_view userId)
{
    const std::wstring user = XmlEscape(userId);

    // Priority 5 is an ordinary process. Left out it would be 7, which starts
    // the magnifier below normal, behind whatever it is meant to magnify.
    // PT0S is "no limit"; left out it would be 72 hours.
    return std::format(
        L"<?xml version=\"1.0\" encoding=\"UTF-16\"?>"
        L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
        L"<Triggers><LogonTrigger><UserId>{0}</UserId></LogonTrigger></Triggers>"
        L"<Principals><Principal id=\"Author\"><UserId>{0}</UserId>"
        L"<LogonType>InteractiveToken</LogonType><RunLevel>HighestAvailable</RunLevel>"
        L"</Principal></Principals>"
        L"<Settings>"
        L"<MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>"
        L"<DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>"
        L"<StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
        L"<IdleSettings><StopOnIdleEnd>false</StopOnIdleEnd></IdleSettings>"
        L"<ExecutionTimeLimit>PT0S</ExecutionTimeLimit>"
        L"<Priority>5</Priority>"
        L"</Settings>"
        L"<Actions Context=\"Author\"><Exec><Command>\"{1}\"</Command>"
        L"<Arguments>--startup</Arguments></Exec></Actions>"
        L"</Task>",
        user, XmlEscape(exePath));
}

bool RegisterLogonTask(bool validateOnly)
{
    wchar_t exePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0)
    {
        LOG_ERROR("GetModuleFileNameW failed: {}", GetLastError());
        return false;
    }

    const std::wstring user = CurrentUserSid();
    if (user.empty())
    {
        LOG_ERROR("Could not read the current user's SID: {}", GetLastError());
        return false;
    }

    ComPtr<ITaskFolder> root;
    HRESULT hr = OpenRootFolder(root);

    if (SUCCEEDED(hr))
    {
        ComPtr<IRegisteredTask> task;
        hr = root->RegisterTask(
            _bstr_t(kTaskName), _bstr_t(BuildLogonTaskXml(exePath, user).c_str()),
            validateOnly ? TASK_VALIDATE_ONLY : TASK_CREATE_OR_UPDATE,
            _variant_t(), _variant_t(), TASK_LOGON_INTERACTIVE_TOKEN, _variant_t(), &task);
    }

    if (FAILED(hr))
    {
        LOG_ERROR("Could not register the logon task: 0x{:08X}", static_cast<unsigned long>(hr));
        return false;
    }
    return true;
}

bool RemoveLogonTask()
{
    ComPtr<ITaskFolder> root;
    HRESULT hr = OpenRootFolder(root);
    if (SUCCEEDED(hr))
        hr = root->DeleteTask(_bstr_t(kTaskName), 0);

    if (FAILED(hr) && hr != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
    {
        LOG_ERROR("Could not remove the logon task: 0x{:08X}", static_cast<unsigned long>(hr));
        return false;
    }
    return true;
}

#ifdef _DEBUG
void LogonTaskSelfCheck()
{
    const std::wstring xml = BuildLogonTaskXml(L"C:\\Tom & Jerry\\BetterMagnifier.exe", L"S-1-5-21-1");
    const auto has = [&](const wchar_t* text) { return xml.find(text) != std::wstring::npos; };

    // Each of these has a default that breaks an application meant to stay up.
    BM_SELFCHECK(has(L"<DisallowStartIfOnBatteries>false<"));
    BM_SELFCHECK(has(L"<StopIfGoingOnBatteries>false<"));
    BM_SELFCHECK(has(L"<ExecutionTimeLimit>PT0S<"));
    BM_SELFCHECK(has(L"<Priority>5<"));

    BM_SELFCHECK(has(L"<RunLevel>HighestAvailable<"));
    BM_SELFCHECK(has(L"<Arguments>--startup<"));
    BM_SELFCHECK(has(L"<Command>\"C:\\Tom &amp; Jerry\\BetterMagnifier.exe\"<"));

    LOG_INFO("LogonTaskSelfCheck passed");
}
#endif

} // namespace BetterMagnifier
