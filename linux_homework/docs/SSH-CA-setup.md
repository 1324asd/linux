# SSH CA 绑定 VIP 房间

## 步骤
1. 生成 CA：
```
sudo ssh-keygen -t ed25519 -f /etc/ssh/proxx_ca -C proxx-ca
```
2. 配置 sshd：
```
echo "TrustedUserCAKeys /etc/ssh/trusted_user_ca_keys" | sudo tee /etc/ssh/sshd_config.d/proxx_ca.conf
sudo bash -lc 'cat /etc/ssh/proxx_ca.pub >> /etc/ssh/trusted_user_ca_keys'
```
3. ForceCommand 至 VIP 房间（连接本机 4001）：
```
cat <<'EOF' | sudo tee -a /etc/ssh/sshd_config.d/proxx_vip.conf
Match principal "vip"
    ForceCommand /usr/local/bin/proxx_vip_room
    PermitTTY yes
    X11Forwarding no
    AllowTcpForwarding no
EOF
echo '#!/usr/bin/env bash' | sudo tee /usr/local/bin/proxx_vip_room
echo 'exec /usr/bin/nc -q 0 127.0.0.1 4001' | sudo tee -a /usr/local/bin/proxx_vip_room
sudo chmod +x /usr/local/bin/proxx_vip_room
sudo systemctl restart sshd
```
4. 为用户签发证书（principal=vip）：
```
ssh-keygen -s /etc/ssh/proxx_ca -I user1 -n vip -V +52w /home/user1/.ssh/id_ed25519.pub
```
5. 用户使用已有私钥登录，sshd 自动识别 `id_ed25519-cert.pub` 并进入 VIP：
```
ssh user1@server
```


