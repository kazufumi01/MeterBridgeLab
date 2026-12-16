; MSN010 Gain and Meter — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=<ver> packaging\win\MSN010-GainMeter.iss
; AppId は製品ごとに固定。更新で変えない
#define MyAppName "MSN010 Gain and Meter"
#define BaseName "MSN010-GainMeter"
#define Target "MeterBridge"
#define AppGuid "{{50350412-53DF-4463-B36B-60C300B06509}"
#define SupportURL "https://github.com/kazufumi01/MeterBridgeLab/issues"
#include "common.iss"
