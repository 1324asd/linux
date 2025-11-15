# Proxx 守护进程扫雷：快速上手手册

本手册覆盖从编译、部署到体验 Web/终端两种玩法的完整流程，同时解释主要组件之间如何协作。

## 1. 系统架构概览
- `minesrv`：TCP 文本扫雷服务器，主进程监听端口 4001；每个客户端连接会 `fork()` 出子进程执行游戏回合。
- `leaderboardd`：排行榜守护进程，监听 UNIX DGRAM 套接字 `/run/proxx/score.sock`，负责记录成绩与维护 `/var/lib/proxx/leaderboard.json`。
- Web 层（可选）：原有 `proxx-main` 前端 + WebAuthn 2FA（`webauthn/webauthn-server.js`）。
- SSH VIP：通过 SSH 证书 (CA) 绑定的特权房间，借助 `ForceCommand` 直连本地游戏。

核心流程：
1. 玩家连接 `minesrv`（终端或 VIP），完成一局后子进程向 `leaderboardd` 发成绩。
2. 守护进程更新日志与排行榜；前端或 CLI 读取 `leaderboard.json` 展示。
3. Web 端进入“排位赛”前检查 WebAuthn Cookie；无则要求二次验证。

## 2. 前置条件
- Linux 发行版（包含 systemd）
- 构建工具：`gcc`/`clang`、`make` 或基础 build-essential
- Node.js ≥ 18（用于 WebAuthn 示例）
- `nc`/`telnet` 用于快速测试

## 3. 编译守护进程与服务器

```bash
git clone <repo> proxx && cd proxx
bash scripts/build.sh        # 生成 build/leaderboardd 与 build/minesrv
```

## 4. 部署到系统

```bash
sudo useradd -r -s /usr/sbin/nologin proxx || true
sudo install -o proxx -g proxx -d /var/lib/proxx /run/proxx
sudo install -m 0755 build/leaderboardd /usr/local/bin/leaderboardd
sudo install -m 0755 build/minesrv /usr/local/bin/minesrv
sudo install -m 0644 deploy/systemd/proxx-leaderboardd.service /etc/systemd/system/
sudo install -m 0644 deploy/systemd/proxx-minesrv.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now proxx-leaderboardd proxx-minesrv
```

验证：
```bash
sudo systemctl status proxx-leaderboardd proxx-minesrv
ls -l /run/proxx/score.sock /var/lib/proxx
```

## 5. 快速体验终端扫雷
1. 在本机或远程终端执行：`nc 127.0.0.1 4001`
2. 输入用户名，使用 `open x y`（演示版本无需坐标，自带简化逻辑），`quit` 退出
3. 游戏结束后输出胜负及用时
4. 查看排行榜：`cat /var/lib/proxx/leaderboard.json`

流程详情：
- 客户端连接后主进程 `accept()`，随后 `fork()` 子进程处理输入
- 子进程记录开始时间、运行游戏逻辑
- 结束时组装 `ProxxScoreMsg`，通过 `/run/proxx/score.sock` 发送给 `leaderboardd`
- 守护进程写入 `scores.log` 与排序后的 `leaderboard.json`

## 6. WebAuthn 二次验证（Web 玩家）
1. 启动服务：
   ```bash
   cd webauthn
   npm install
   RP_ID=your.domain.com ORIGIN=https://your.domain.com npm start
   ```
2. 前端在进入排位赛前：
   - `POST /webauthn/register/options` / `verify` 完成注册
   - `POST /webauthn/authn/options` / `verify` 完成登录，服务端设置 `proxx_2fa` Cookie
3. 参考 `docs/frontend-wiring.md` 将校验逻辑接入 UI

角色：
- WebAuthn 服务器仅提供认证 API，结果由浏览器保存 Cookie
- 前端只要检测 `proxx_2fa` 即可判断二次验证是否完成

## 7. SSH CA 特权房间
按 `docs/SSH-CA-setup.md` 的步骤：
1. 生成 CA 并写入 `TrustedUserCAKeys`
2. 通过 `Match principal "vip"` 配置 `ForceCommand` 到 `/usr/local/bin/proxx_vip_room`
3. 该脚本默认 `nc 127.0.0.1 4001`，也可改为专用 VIP 端口
4. 管理员使用 CA 为提交的公钥签发 `principal=vip` 的证书

玩家使用带证书的私钥登录 `ssh user@host`，即自动进入 VIP 房间，实现与终端客户端同样的游戏流程。

## 8. 游戏完整流程说明

### 标准终端房
1. 玩家（或前端代理）连接 TCP 4001
2. `minesrv` 主进程 `fork()`，子进程欢迎玩家、收集用户名
3. 游戏循环：
   - 接收命令（`open x y`、`quit` 等）
   - 更新内部状态（示例版使用 5 次 `open` 即结束，可扩展为真实扫雷 map）
   - 在胜负确定或玩家退出时结束
4. 子进程统计耗时、是否胜利，构造 `ProxxScoreMsg`
5. 通过 `/run/proxx/score.sock` 向 `leaderboardd` 发送消息后退出
6. 守护进程刷新日志与 JSON 排行榜；前端、运维或 CLI 可立即读取

### Web 排位赛房
1. 用户在 Web 端登录基础账号（PAM/SSO），进入排位赛前执行 WebAuthn
2. 前端请求 `/api` 创建或加入排位赛（可复用 `minesrv` 或单独实现 WebSocket 玩法）
3. 游戏完成后同样调用 backend 将成绩送入 UNIX 套接字
4. 前端轮询或订阅 `leaderboard.json`（或 REST API）更新排名

### VIP 房
1. 用户使用带 CA 证书的 SSH 私钥登录
2. sshd 匹配 principal `vip`，执行 `ForceCommand` -> `proxx_vip_room` 脚本
3. 脚本连接游戏服务器（可以是特殊端口、额外功能、不同难度）
4. 后续流程与标准房一致，成绩照常汇总

## 9. 运维要点
- 日志：`journalctl -u proxx-*`
- 文件权限：`/run/proxx/score.sock` 需 `0660`，`proxx:proxx`；排行榜文件在 `/var/lib/proxx`
- 扩展：可添加真实扫雷棋盘、通过 REST/WebSocket 发布排行榜、接入 Prometheus 指标
- 安全：结合 SELinux/AppArmor、`fail2ban`、HTTPS 反代等方案可获取更多课程加分

> 更多细节请结合 `docs/README-ops.md`、`docs/SSH-CA-setup.md`、`docs/frontend-wiring.md` 与 `webauthn/README.md` 一同参考。


