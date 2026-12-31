# 本地测试客户端 TLS 身份工具

本工具配合现有 Heaven 网络模块使用。新增身份文件及指定独立客户端的信任适配已由用户批准，方案记录在 `Test/Client20261030/待批准方案.md`。服务端逻辑仍在原 Heaven、Bishop 和 GameServer 中。

## 构建

在项目根目录运行：

```powershell
& .\Sources\S3Tools\ClientTls\Build.ps1
```

需要已有 Visual Studio 2022 C++ 工具和 `Test/Dependencies/OpenSSL` 的 Win32 `/MT` 静态依赖。编译产物仅写入 `Test/Client20261030/Tools`。

其他轮次可通过 `-OutputRoot F:\mxd\Jx\Test\Client20261103\Tools` 将工具编译到该轮测试目录。

## 身份生成

```powershell
& .\Test\Client20261030\Tools\CreateLocalIdentity.exe `
    .\Resources\ServerConfig\ClientTls\server-cert.pem `
    .\Resources\ServerConfig\ClientTls\server-key.pem
```

目标目录须预先存在。只在初次建立已批准身份或明确批准轮换时运行；任一目标文件已存在就拒绝执行，不覆盖已有证书或私钥。若创建中断留下单个文件，先核实原因与配对状态，再处理，不得直接重复生成并覆盖。

证书有效期一年，使用随机 RSA-3072 密钥。私钥文件关闭 ACL 继承，仅允许文件所有者与 SYSTEM 访问。两个 PEM 内部含来源、用途、加载和轮换说明。不要把私钥复制到客户端、提交 Git 或写入日志。

Heaven 在启动时从 EXE 目录的 `../../Resources/ServerConfig/ClientTls` 读取这对文件；缺失、格式错误、过期或不匹配会导致 TLS 监听初始化失败。Bishop 与 GameServer 使用同一身份，重启后指纹保持一致。

## 独立客户端适配

```powershell
& .\Test\Client20261030\Tools\PatchClientTrust.exe `
    .\Test\Client20261030\BeforeDeployment\20261101-002601\Client\Game.unpacked.20261030.exe `
    .\Resources\ServerConfig\ClientTls\server-cert.pem `
    .\Test\Client20261030\Game.unpacked.20261030.local-pin-call.exe
```

补丁只接受后台 GUI IDA 核对过的原始 EXE，按完整 SHA256 选择独立地址表：

| 构建 | 大小 | 原始 SHA256 |
| --- | --- | --- |
| 2026-10-30 | 32,083,968 | `2F795666BC02B4948B6B7416855272FF703C543CE404523AD44E4727912975BF` |
| 2026-11-03 | 32,313,344 | `6EF957059B1A8EF28A24BA14038018D8710AFAF524D2FCD68C40761467D05D27` |
| 2026-11-12 | 32,247,808 | `2755912E00E7CA4EF49BBED520460965A3AC5FAAF789D8EAF8B60AC444712E86` |
| 2026-11-19 | 32,145,408 | `B01F10674D4D5A9F6743864009804FFB8CC5D4964EB9D94D32E35C209153A19A` |
| 2026-11-26 | 31,940,608 | `4DC8AB0909F1AD13F92AFBB8D6E88598DAFFCAA67A26B96AEA9D84006EF1F30F` |
| 2026-12-03 | 32,006,144 | `A0B0D6A1775BD2765AA2885A0CDFA13F790FD510F00E2E37E50D57330E0777B5` |
| 2026-12-14 | 32,034,816 | `727830AC521063D5E016835BB46432C4794E323BD91AB52D884E80A5A16C9262` |
| 2026-12-17 | 32,473,088 | `F3DEC520AB18A712A11A2503855410C1A472AAA1022BE1CF1E5318D77EE546FC` |
| 2026-12-26 | 31,211,520 | `224A5A227E635B4678420AEF3F507F6528B6ECE53337C626423406989C88EE42` |
| 2026-12-31 | 30,863,360 | `BF34ABD709BF3F3198F2AFB0A9C8B50AF3AD278CCEB5A84A64F8C6B8D689A736` |

上述构建均为 x86，固定映像基址 `0x400000`，未启用 ASLR。未知构建或已修改构建拒绝处理，不按版本文件名或统一地址增量推测布局。

新版使用示例（输入必须为尚未部署补丁的原始文件，输出必须不存在）：

```powershell
& .\Sources\S3Tools\ClientTls\Build.ps1 -OutputRoot F:\mxd\Jx\Test\Client20261103\Tools
& .\Test\Client20261103\Tools\PatchClientTrust.exe `
    .\Test\Client20261103\Game.unpacked.20261103.original.exe `
    .\Resources\ServerConfig\ClientTls\server-cert.pem `
    .\Test\Client20261103\Game.unpacked.20261103.local.exe
```

工具在新的 `.jxtls` 只读可执行节中加入初始化代码和本地公开 DER。原 `SSL_CTX_new_ex` 入口的完整 5 字节指令转到该代码；它先调用原初始化，再使用客户端自带的 `d2i_X509`、`X509_STORE_add_cert` 追加公开证书，释放临时 X509 引用。证书解析或追加失败会释放新 context 并返回 NULL，不跳过校验。原证书验证函数、原正式服证书及其加载代码保持原字节。工具不读取私钥。

该版本在 TLS 握手成功后还核对证书公钥的 SPKI SHA-256。工具从同一公开证书计算本地指纹，在登录流程 `0x679AF8` 的既有 CALL 处追加参数适配：通过客户端已有的 `getpeername` 导入核对实际远端地址，仅当地址恰为 IPv4 `127.0.0.1`、原校验名称为 `fs.seayoo.com`、原预期值为正式服已确认指纹时，改用本地公钥指纹，随后进入完整保留的原连接函数 `0x69E730` 和原比较代码。其他地址、名称、预期值或地址查询失败均保留原参数；错误公钥仍被原逻辑拒绝。不接受所有回环地址，不取消证书链、名称或公钥核对。早期修改受保护函数入口的候选未通过实测，已经撤回，不应部署。

上段 `0x679AF8` / `0x69E730` 为10月30日构建；11月3日构建分别为 `0x679BA8` / `0x69E7F0`。新版 `SSL_CTX_new_ex` 为 `0x8D9D30`，`getpeername` IAT为 `0x22C40A0`。地址、调用约定和 `SSL_CTX->cert_store` 偏移只适用于各自哈希。不得直接套用到其他版本；输入或输出不满足前置条件时工具拒绝操作，输出也不覆盖。

候选必须先在 Test 验证。替换 `Release/Client/Game.unpacked.20261030.exe` 前，关闭占用客户端并将原 EXE 备份到 Test。不要替换 `D:/Program Files/Kingsoft/FSOnline` 中的正式客户端。

11月3日适配只替换用户指定的 `Release/Client/Game.unpacked.20261103.exe`，备份、后台 GUI IDA 记录与验证结果位于 `Test/Client20261103`。候选SHA256为 `497A767AAE0519407A7C95E1A4A7FF9451445F7D5C1BB096386A18083CE6E1D7`。原生九种公钥范围测试、四种信任初始化测试、精确修改范围核对和旧版输出逐字节回归已通过；真实新版客户端画面与交互须另行验收，不能由这些测试代替。

2026-11-03本轮部署后，用户反馈“测试没问题，可以进入”。真实服务端日志确认登录和游戏端口均完成TLS 1.3，账号认证成功、返回3个角色，并有约75秒的进图后请求、移动、停步及心跳记录，实际连接0条TLS错误。部署记录已标记 `ActualClientVerified=true`，结果见 `Test/Client20261103/actual-client-verification.json`。这不代表所有NPC、传送点或长期游戏过程均已验证。

## 验证与回退

2026-11-12 构建的地址由后台 GUI IDA 单独核对：SSL_CTX_new_ex `0x8D6F30`、SSL_CTX_free `0x8D66C0`、d2i_X509 `0x974CF0`、X509_STORE_add_cert `0x971EE0`、X509_free `0x974B80`、原连接入口 `0x69EAC0`、登录CALL `0x679E78`、getpeername IAT `0x22B40C0`。证书存储仍在context+0x14，沿用既有公开证书和严格本地对端选择条件。

本轮输入为 `Test/Client20261112/Game.unpacked.original.exe`；使用 `Build.ps1 -OutputRoot F:\mxd\Jx\Test\Client20261112\Tools` 构建工具，输出 `Test/Client20261112/Game.unpacked.20261112.local.exe`。候选SHA256为 `1671DD6DBAF8020BB83AD32CA04C5BBB9BE58184E1BBC08F01079DE666716B61`，部署到用户指定的 `Release/Client/Game.unpacked.exe`，备份在 `Test/Client20261112/BeforeDeployment/Game.unpacked.exe`。没有覆盖带日期的旧客户端。

本轮原生公钥选择9场景、信任初始化4场景、修改范围与工具拒绝回归通过；原文件范围仅改变30字节，原受保护连接入口、启动引导和重建导入保留。服务端TLS1.3登录、进图与心跳回归通过。用户随后反馈“已测试，当前暂未发现问题”，真实客户端登录和游戏连接均完成TLS1.3，约151秒日志快照包含182条游戏请求、移动和心跳，无TLS错误。本轮接入已通过用户实测，详见 `DevDoc/2026-11-12-新版客户端接入适配.md`。

`Test/Client20261030/VerifyTrustHook.cmd` 执行候选中的真实 x86 初始化代码，以隔离的 OpenSSL 调用夹具核对成功、原初始化失败、DER 失败、追加失败四种返回及引用释放行为。后台 GUI IDA 的候选代码反汇编记录在 `trust-candidate-asm.result.json`。

`VerifyPinHook.cmd` 执行候选中实际的 x86 参数适配代码，核对本地正确公钥、正式服原指纹、错误公钥、查询失败、其他名称、其他预期值、非本地地址、IPv6 及其他回环地址九种场景，并检查调用约定及寄存器保存。隔离夹具只把两处外部调用目标绑定到测试桩，不执行正式客户端的原连接代码；其逻辑分支、参数、寄存器保存和数据均取自候选。后台 GUI IDA 的最终候选反汇编记录在 `pin-call-candidate-asm2.result.json`。

`Verify-ClientPatch.py` 核对原文件变更仅位于预期 PE 头、初始化入口 5 字节、登录 CALL 5 字节和新增节，并从资源公开证书重新计算 SPKI 指纹核对候选数据；单独确认受保护函数入口字节没有变化。`Verify-Identity.py` 核对固定指纹、TLS 1.3、证书和主机名；同时检查无信任、错误信任、错误主机名及 TLS 1.2 被拒绝。`Verify-Transport.py` 和 `Verify-World.py` 现在均启用证书验证。

模拟测试不能替代真实客户端。须继续用指定 EXE 实测服务器选择、账号登录、已有角色进图、移动和驻留，并核对服务端 `tls_ready` 与业务请求日志。

2026-11-01 已完成该轮真实客户端测试，用户反馈暂未发现异常，登录和游戏监听均完成 TLS 1.3，角色列表、进图、移动和心跳有日志依据。实际记录见 `Test/Client20261030/actual-client-pin-verification.json`，当前已部署 SHA256 为 `1480DD54638B7B7DBAB9BC0AFB33F4A1B5DFA0FE759D16E03276163DC2010B6C`。本轮约 35 秒的通信记录不能代替长期稳定性或其他功能测试。

回退时先退出测试客户端并确认账号离线，再从 `Test/Client20261030/BeforeDeployment` 对应备份恢复客户端和 Heaven.dll，重新启动原服务。固定证书文件可以保留；旧程序不会读取它们。不要为回退修改 Windows 根证书库。

2026-11-26 profile and deployment: `DevDoc/2026-11-26-新版客户端接入适配.md`. Build with `-OutputRoot F:\mxd\Jx\Test\Client20261126\Tools`; use `Test/Client20261126/Game.unpacked.original.exe` as the exact input. This input already includes the seven-cache reboot fix. The deployed client passed user testing and actual TLS transport verification; no machine reboot was performed in this task.

2026-12-14 profile and deployment: `DevDoc/2026-12-14-新版客户端接入适配.md`. Build with `-OutputRoot F:\mxd\Jx\Test\Client20261214\Tools`; use `Test/Client20261214/Game.unpacked.original.exe` as the exact input (`0x008DB210` / `0x0067A8B8` / `0x0069F500` / `getpeername` IAT `0x022800E8`). Deployed SHA256: `2C8C7AFE364D340109D3341FAEEF4A18ABD4CC0F46C9EF5224463C324B3AD4F1`.

2026-12-17 profile and deployment: `DevDoc/2026-12-17-新版客户端接入适配.md`. Build with `-OutputRoot F:\mxd\Jx\Test\Client20261217\Tools`; use `Test/Client20261217/Game.unpacked.original.exe` as the exact input (`0x008DD0B0` / `0x0067BE08` / `0x006A0A80` / `getpeername` IAT `0x022EB0E8`). Deployed SHA256: `119977B56511A589CE117D0E21BD0A77795827893EF5548E92FFB312FA7FAB2B`.

2026-12-26 profile and deployment: `DevDoc/2026-12-26-新版客户端接入适配.md`. Note upstream switched to OpenSSL 3.0.18 (`SSL_CTX_new_ex` 5-byte prologue changed to `56 8B 74 24 10` = `push esi; mov esi, [esp+10h]`; `cert_store` remains `+0x14`). Build with `-OutputRoot F:\mxd\Jx\Test\Client20261226\Tools`; use `Test/Client20261226/Game.unpacked.original.exe` as the exact input (`0x008B4580` / `0x0067BB28` / `0x006A0780` / `getpeername` IAT `0x021B7098`). Deployed SHA256: `697A1C069B8FD1725EB3C7D4C90163950D40D6E247FFE49CDED9C3523A6D28E5`. Pending actual client login/world verification.

2026-12-31 profile and deployment: `DevDoc/2026-12-31-新版客户端接入适配.md`. Retains OpenSSL 3.0.18 (`SSL_CTX_new_ex` 5-byte prologue `56 8B 74 24 10`, `cert_store` `+0x14`). Build with `-OutputRoot F:\mxd\Jx\Test\Client20261231\Tools`; use `Test/Client20261231/Game.unpacked.original.exe` as the exact input (`0x008B47D0` / `0x0067BBE8` / `0x006A0830` / `getpeername` IAT `0x02162098`). Deployed SHA256: `5AE92AC9FAB3E574EC06149648A6C04062AE85CC38DBF82726902312B284FEF1`. Pending actual client login/world verification.
