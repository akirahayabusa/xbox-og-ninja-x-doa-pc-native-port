// One argument of a program's command line, quoted so that CommandLineToArgvW gives back exactly it. A folder typed with a
// backslash at its end ("D:\", "D:\saves\" as launcher.ini's hdd) put between plain quotes swallows the closing quote and
// joins the arguments after it to the folder's name.
#pragma once

#include <string>

inline std::wstring quoted(const std::wstring &arg)
{
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') {
            backslashes++;
            continue;
        }
        out.append(c == L'"' ? 2 * backslashes + 1 : backslashes, L'\\'); // doubled before a quote only, and the quote escaped
        backslashes = 0;
        out += c;
    }
    out.append(2 * backslashes, L'\\');
    return out + L"\"";
}
