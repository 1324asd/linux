import express from 'express';
import cookieParser from 'cookie-parser';
import {
	generateRegistrationOptions,
	verifyRegistrationResponse,
	generateAuthenticationOptions,
	verifyAuthenticationResponse,
} from '@simplewebauthn/server';

const rpID = process.env.RP_ID || 'localhost';
const rpName = 'Proxx';
const origin = process.env.ORIGIN || `https://${rpID}`;
const users = new Map(); // userId => { id, name, credentials: [...] }
const challenges = new Map();

const app = express();
app.use(express.json({ limit: '1mb' }));
app.use(cookieParser());

app.post('/webauthn/register/options', (req, res) => {
	const { userId, username } = req.body || {};
	if (!userId || !username) return res.status(400).json({ error: 'userId and username required' });
	const user = users.get(userId) || { id: userId, name: username, credentials: [] };
	users.set(userId, user);
	const opts = generateRegistrationOptions({
		rpID, rpName,
		userID: user.id, userName: user.name,
		attestationType: 'none',
		excludeCredentials: user.credentials.map(c => ({ id: c.credentialID, type: 'public-key' })),
		authenticatorSelection: { userVerification: 'preferred' },
	});
	challenges.set(user.id, opts.challenge);
	res.json(opts);
});

app.post('/webauthn/register/verify', async (req, res) => {
	try {
		const { userId, attResp } = req.body || {};
		const expectedChallenge = challenges.get(userId);
		const { verified, registrationInfo } = await verifyRegistrationResponse({
			response: attResp, expectedChallenge, expectedOrigin: origin, expectedRPID: rpID,
		});
		if (!verified) return res.status(400).json({ ok: false });
		const user = users.get(userId);
		user.credentials.push({
			credentialID: Buffer.from(registrationInfo.credentialID),
			credentialPublicKey: registrationInfo.credentialPublicKey,
			counter: registrationInfo.counter,
		});
		challenges.delete(userId);
		res.json({ ok: true });
	} catch (e) {
		res.status(400).json({ error: String(e) });
	}
});

app.post('/webauthn/authn/options', (req, res) => {
	const { userId } = req.body || {};
	const user = users.get(userId);
	if (!user) return res.status(404).json({ error: 'user not found' });
	const opts = generateAuthenticationOptions({
		rpID,
		allowCredentials: user.credentials.map(c => ({ id: c.credentialID, type: 'public-key' })),
		userVerification: 'preferred',
	});
	challenges.set(userId, opts.challenge);
	res.json(opts);
});

app.post('/webauthn/authn/verify', async (req, res) => {
	try {
		const { userId, authResp } = req.body || {};
		const user = users.get(userId);
		if (!user) return res.status(404).json({ error: 'user not found' });
		const cred = user.credentials.find(c => c.credentialID.equals(Buffer.from(authResp.rawId, 'base64url')));
		const { verified, authenticationInfo } = await verifyAuthenticationResponse({
			response: authResp, expectedChallenge: challenges.get(userId), expectedOrigin: origin, expectedRPID: rpID,
			authenticator: cred,
		});
		if (!verified) return res.status(400).json({ ok: false });
		cred.counter = authenticationInfo.newCounter;
		challenges.delete(userId);
		res.cookie('proxx_2fa', 'ok', { httpOnly: true, sameSite: 'lax', secure: true, maxAge: 10*60*1000 });
		res.json({ ok: true });
	} catch (e) {
		res.status(400).json({ error: String(e) });
	}
});

const port = process.env.PORT || 8080;
app.listen(port, () => console.log(`WebAuthn server listening on ${port}`));


