import { useState } from 'react';

import { Button, TextField, toast } from 'components/ui';

import '../SignIn.css';
import { HttpError, setToken, signIn } from './api';

interface SignInProps {
  onSignedIn: () => void;
}

const SignIn = ({ onSignedIn }: SignInProps) => {
  const [username, setUsername] = useState('');
  const [password, setPassword] = useState('');
  const [processing, setProcessing] = useState(false);

  const doSignIn = async () => {
    if (!username || !password) {
      toast.warning('Please enter the admin username and password');
      return;
    }
    setProcessing(true);
    try {
      const { access_token } = await signIn(username, password);
      setToken(access_token);
      onSignedIn();
    } catch (error) {
      if (error instanceof HttpError && error.status === 401) {
        toast.warning('Invalid login details');
      } else if (error instanceof HttpError && error.status === 429) {
        toast.warning('Too many failed sign-ins, try again in a few minutes');
      } else {
        toast.error('Error: ' + (error as Error).message);
      }
      setProcessing(false);
    }
  };

  return (
    <main className="signin">
      <form
        className="signin-card"
        noValidate
        onSubmit={(e) => {
          e.preventDefault();
          void doSignIn();
        }}
      >
        <div className="signin-brand">
          <span className="rc-logo">
            <img className="signin-logo" src="/app/icon.png" alt="" />
            <svg className="rc-plaster" viewBox="0 0 60 20" aria-hidden="true">
              <rect x="0.5" y="0.5" width="59" height="19" rx="9.5" />
              <rect className="pad" x="21" y="3" width="18" height="14" rx="2" />
              <path d="M8 7h.1M13 7h.1M8 13h.1M13 13h.1M47 7h.1M52 7h.1M47 13h.1M52 13h.1" />
            </svg>
          </span>
          <h1>EMS-ESP</h1>
          <p className="signin-sub">Recovery</p>
        </div>
        <div className="signin-fields">
          <TextField
            label="Username"
            name="username"
            autoComplete="username"
            autoCapitalize="none"
            autoCorrect="off"
            autoFocus
            fullWidth
            disabled={processing}
            value={username}
            onInput={(e) => setUsername(e.currentTarget.value)}
          />
          <TextField
            type="password"
            label="Password"
            name="password"
            autoComplete="current-password"
            fullWidth
            disabled={processing}
            value={password}
            onInput={(e) => setPassword(e.currentTarget.value)}
          />
          <Button
            type="submit"
            icon="login"
            className="signin-submit"
            disabled={processing}
          >
            Sign In
          </Button>
        </div>
      </form>
      <footer className="signin-foot">
        <a href="https://emsesp.org" target="_blank" rel="noreferrer">
          Documentation
        </a>
        <span>·</span>
        <a
          href="https://github.com/emsesp/EMS-ESP32"
          target="_blank"
          rel="noreferrer"
        >
          GitHub
        </a>
      </footer>
    </main>
  );
};

export default SignIn;
