## WebAuthn 二次验证（最小示例）

### 启动
```
cd webauthn
npm install
RP_ID=your.domain.com ORIGIN=https://your.domain.com npm start
```

### API
- POST `/webauthn/register/options` { userId, username }
- POST `/webauthn/register/verify` { userId, attResp }
- POST `/webauthn/authn/options` { userId }
- POST `/webauthn/authn/verify` { userId, authResp } -> 设置 `proxx_2fa` Cookie

在前端进入“高分房/排位赛”前检查 Cookie，未通过则弹出 WebAuthn。


