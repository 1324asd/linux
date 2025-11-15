# 前端接入 WebAuthn 与特权房间门槛

## 判定逻辑
- 用户访问“高分房/排位赛”时需通过二次验证：
  - 浏览器端检查 `proxx_2fa` Cookie 是否存在且有效
  - 若无，则引导执行 WebAuthn 登录流程

## 伪代码
```javascript
async function ensure2FA(userId) {
  const ok = document.cookie.includes('proxx_2fa=ok');
  if (ok) return true;
  const opts = await fetch('/webauthn/authn/options',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({userId})}).then(r=>r.json());
  // 转换 Base64URL -> Uint8Array 省略，请参考 @simplewebauthn/browser
  const assertion = await navigator.credentials.get({ publicKey: opts });
  const res = await fetch('/webauthn/authn/verify',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({userId,authResp: assertion})}).then(r=>r.json());
  return !!res.ok;
}
```

## 入口守卫
在进入“排位赛”路由或点击按钮前调用 `ensure2FA`，失败则提示并留在当前页。


