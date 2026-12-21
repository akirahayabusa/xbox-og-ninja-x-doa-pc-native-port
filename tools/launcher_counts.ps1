# $asks, $helps: how many confirmations and settings' helps the launcher has, counted in launcher\src\app.h, for the scripts
# that open them all (launcher_clicks.ps1, ngb_checks.ps1). Written down there they fell behind: 18 and 14 of 22, 28 of 35.
$app = [IO.File]::ReadAllText("$PSScriptRoot\..\launcher\src\app.h")
$asks = [regex]::Matches([regex]::Match($app, 'enum \{ (kAskOverwrite[^}]*)\}').Groups[1].Value, 'kAsk\w+').Count
$helps = [regex]::Matches([regex]::Match($app, '(?s)kSettingHelp\[\] = \{(.*?)\n\};').Groups[1].Value, '\{Str::').Count
if ($asks -lt 22 -or $helps -lt 35) { throw "app.h's lists not read ($asks confirmations, $helps helps)" }
