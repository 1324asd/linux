# Proxx 守护进程模式部署与运维

## 编译

```
bash scripts/build.sh
```

生成：
- `build/leaderboardd`
- `build/minesrv`

## 安装

```
sudo useradd -r -s /usr/sbin/nologin proxx || true
sudo install -o proxx -g proxx -d /var/lib/proxx /run/proxx
sudo install -m 0755 build/leaderboardd /usr/local/bin/leaderboardd
sudo install -m 0755 build/minesrv /usr/local/bin/minesrv
sudo install -m 0644 deploy/systemd/proxx-leaderboardd.service /etc/systemd/system/
sudo install -m 0644 deploy/systemd/proxx-minesrv.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now proxx-leaderboardd proxx-minesrv
```

## 验证

```
nc 127.0.0.1 4001
# 输入用户名，执行几次 open，退出
cat /var/lib/proxx/leaderboard.json
journalctl -u proxx-* -e
```

## SSH CA VIP 房间

在服务器上：

```
sudo ssh-keygen -t ed25519 -f /etc/ssh/proxx_ca -C proxx-ca
sudo bash -lc 'cat /etc/ssh/proxx_ca.pub >> /etc/ssh/trusted_user_ca_keys'
sudo bash -lc "printf '%s\n%s\n' 'TrustedUserCAKeys /etc/ssh/trusted_user_ca_keys' 'Match principal \"vip\"\\n    ForceCommand /usr/local/bin/proxx_vip_room\\n    PermitTTY yes\\n    X11Forwarding no\\n    AllowTcpForwarding no' >> /etc/ssh/sshd_config.d/proxx.conf"
echo '#!/usr/bin/env bash' | sudo tee /usr/local/bin/proxx_vip_room
echo 'exec /usr/bin/nc -q 0 127.0.0.1 4001' | sudo tee -a /usr/local/bin/proxx_vip_room
sudo chmod +x /usr/local/bin/proxx_vip_room
sudo systemctl restart sshd
```

为用户签发：

```
ssh-keygen -s /etc/ssh/proxx_ca -I user1 -n vip -V +52w /home/user1/.ssh/id_ed25519.pub
```

用户登录（自动进入 VIP 房间）：

```
ssh -i ~/.ssh/id_ed25519 user1@server
```

## WebAuthn 二次验证（Web）

建议使用 `@simplewebauthn/server`（Node）或 duo-labs/webauthn（Go）。最小示例见项目根的 `webauthn/`。

## 故障排查
- Socket 权限：确保 `/run/proxx/score.sock` 存在且权限为 0660，`minesrv` 与 `leaderboardd` 同属 `proxx` 用户/组
- 文件权限：`/var/lib/proxx` 需 `proxx:proxx` 拥有
- SELinux/AppArmor：初期可暂时宽松模式，收集 AVC，再收敛策略
- 日志轮换：如用 logrotate 轮转 `/var/lib/proxx/scores.log`，建议 `copytruncate`


