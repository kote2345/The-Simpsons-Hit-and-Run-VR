package com.simpsonsHitAndRun.vr;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.IBinder;
import android.os.RemoteException;

// SDL and the game's native singletons require a fresh process. Keep a
// foreground activity alive until the previous OpenXR session has exited.
public final class ModRestartActivity extends Activity {
    private IBinder game;
    private final IBinder.DeathRecipient stopped = () -> runOnUiThread(this::relaunch);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        game = getIntent().getExtras().getBinder("gameLifetime");
        try {
            game.linkToDeath(stopped, 0);
        } catch (RemoteException alreadyStopped) {
            relaunch();
        }
    }

    private void relaunch() {
        if (isFinishing() || isDestroyed()) return;
        startActivity(new Intent(this, SimpsonsActivity.class)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        finish();
    }

    @Override protected void onDestroy() {
        if (game != null && game.isBinderAlive()) game.unlinkToDeath(stopped, 0);
        super.onDestroy();
    }
}
