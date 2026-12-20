package org.ddnet.client;

import android.app.Activity;
import android.content.*;
import android.content.pm.ActivityInfo;
import android.net.Uri;
import android.os.*;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;

import androidx.core.content.ContextCompat;
import androidx.core.graphics.Insets;
import androidx.core.view.DisplayCutoutCompat;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;
import androidx.core.view.WindowInsetsControllerCompat;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

import org.libsdl.app.SDLActivity;

public class ClientActivity extends SDLActivity {

	private static final int COMMAND_RESTART_APP = SDLActivity.COMMAND_USER + 1;
	private static final int REQUEST_OPEN_JSON_DOCUMENT = 0x4601;
	private static final int REQUEST_CREATE_JSON_DOCUMENT = 0x4602;

	private native void nativeSetSafeAreaInsets(int left, int top, int right, int bottom);
	private native void nativeOnMemoryTrim(int level);
	private native void nativeOnImportedDocument(String content);

	private String[] launchArguments = new String[0];
	private String pendingExportJson = null;

	private final Object serverServiceMonitor = new Object();
	private Messenger serverServiceMessenger = null;
	private final ServiceConnection serverServiceConnection = new ServiceConnection() {
		@Override
		public void onServiceConnected(ComponentName name, IBinder service) {
			synchronized(serverServiceMonitor) {
				serverServiceMessenger = new Messenger(service);
			}
		}

		@Override
		public void onServiceDisconnected(ComponentName name) {
			synchronized(serverServiceMonitor) {
				serverServiceMessenger = null;
			}
		}
	};

	@Override
	protected String[] getLibraries() {
		return new String[] {
			"DDNet",
		};
	}

	@Override
	public void onCreate(Bundle savedInstanceState) {
		setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);

		Intent intent = getIntent();
		if(intent != null) {
			String gfxBackend = intent.getStringExtra("gfx-backend");
			if(gfxBackend != null) {
				if(gfxBackend.equals("Vulkan")) {
					launchArguments = new String[] {"gfx_backend Vulkan"};
				} else if(gfxBackend.equals("GLES")) {
					launchArguments = new String[] {"gfx_backend GLES"};
				}
			}
		}

		super.onCreate(savedInstanceState);
		setupWindowCutoutAndImmersive();
	}

	@Override
	protected void onResume() {
		super.onResume();
		applyImmersiveFullscreen();
	}

	@Override
	public void onWindowFocusChanged(boolean hasFocus) {
		super.onWindowFocusChanged(hasFocus);
		if(hasFocus) {
			applyImmersiveFullscreen();
		}
	}

	@Override
	public void onTrimMemory(int level) {
		super.onTrimMemory(level);
		if(level >= ComponentCallbacks2.TRIM_MEMORY_RUNNING_LOW) {
			try {
				nativeOnMemoryTrim(level);
			} catch (UnsatisfiedLinkError ignored) {
			}
		}
	}

	@Override
	public void onLowMemory() {
		super.onLowMemory();
		try {
			nativeOnMemoryTrim(ComponentCallbacks2.TRIM_MEMORY_COMPLETE);
		} catch (UnsatisfiedLinkError ignored) {
		}
	}

	private void setupWindowCutoutAndImmersive() {
		Window window = getWindow();
		if(window == null) {
			return;
		}
		WindowCompat.setDecorFitsSystemWindows(window, false);
		if(Build.VERSION.SDK_INT >= 28) {
			WindowManager.LayoutParams lp = window.getAttributes();
			lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
			window.setAttributes(lp);
		}
		View decor = window.getDecorView();
		ViewCompat.setOnApplyWindowInsetsListener(decor, (v, windowInsets) -> {
			int left = 0;
			int top = 0;
			int right = 0;
			int bottom = 0;
			DisplayCutoutCompat cutout = windowInsets.getDisplayCutout();
			if(cutout != null) {
				left = Math.max(left, cutout.getSafeInsetLeft());
				top = Math.max(top, cutout.getSafeInsetTop());
				right = Math.max(right, cutout.getSafeInsetRight());
				bottom = Math.max(bottom, cutout.getSafeInsetBottom());
			}
			Insets sysCutout = windowInsets.getInsets(WindowInsetsCompat.Type.displayCutout());
			left = Math.max(left, sysCutout.left);
			top = Math.max(top, sysCutout.top);
			right = Math.max(right, sysCutout.right);
			bottom = Math.max(bottom, sysCutout.bottom);
			try {
				nativeSetSafeAreaInsets(left, top, right, bottom);
			} catch (UnsatisfiedLinkError ignored) {
			}
			return ViewCompat.onApplyWindowInsets(v, windowInsets);
		});
		applyImmersiveFullscreen();
	}

	private void applyImmersiveFullscreen() {
		Window window = getWindow();
		if(window == null) {
			return;
		}
		WindowInsetsControllerCompat controller = WindowCompat.getInsetsController(window, window.getDecorView());
		if(controller != null) {
			controller.setSystemBarsBehavior(WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
			controller.hide(WindowInsetsCompat.Type.systemBars());
		}
	}

	// Android 11-15 Scoped Storage SAF document picker (called via JNI on main native thread)
	public void openJsonDocument() {
		runOnUiThread(() -> {
			Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
			intent.addCategory(Intent.CATEGORY_OPENABLE);
			intent.setType("application/json");
			intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {"application/json", "text/plain"});
			startActivityForResult(intent, REQUEST_OPEN_JSON_DOCUMENT);
		});
	}

	public void createJsonDocument(final String suggestedName, final String content) {
		runOnUiThread(() -> {
			pendingExportJson = content;
			Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
			intent.addCategory(Intent.CATEGORY_OPENABLE);
			intent.setType("application/json");
			intent.putExtra(Intent.EXTRA_TITLE, suggestedName != null ? suggestedName : "falconia_hud.json");
			startActivityForResult(intent, REQUEST_CREATE_JSON_DOCUMENT);
		});
	}

	@Override
	protected void onActivityResult(int requestCode, int resultCode, Intent data) {
		super.onActivityResult(requestCode, resultCode, data);
		if(resultCode != Activity.RESULT_OK || data == null || data.getData() == null) {
			if(requestCode == REQUEST_CREATE_JSON_DOCUMENT) {
				pendingExportJson = null;
			}
			return;
		}
		Uri uri = data.getData();
		if(requestCode == REQUEST_OPEN_JSON_DOCUMENT) {
			try (InputStream is = getContentResolver().openInputStream(uri);
				 BufferedReader reader = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8))) {
				StringBuilder sb = new StringBuilder();
				String line;
				while((line = reader.readLine()) != null) {
					sb.append(line).append('\n');
				}
				nativeOnImportedDocument(sb.toString());
			} catch (Exception ignored) {
			}
		} else if(requestCode == REQUEST_CREATE_JSON_DOCUMENT) {
			String toWrite = pendingExportJson;
			pendingExportJson = null;
			if(toWrite != null) {
				try (OutputStream os = getContentResolver().openOutputStream(uri)) {
					if(os != null) {
						os.write(toWrite.getBytes(StandardCharsets.UTF_8));
					}
				} catch (Exception ignored) {
				}
			}
		}
	}

	@Override
	protected void onDestroy() {
		super.onDestroy();
		synchronized(serverServiceMonitor) {
			if(serverServiceMessenger != null) {
				unbindService(serverServiceConnection);
			}
		}
	}

	@Override
	protected String[] getArguments() {
		return launchArguments;
	}

	@Override
	protected boolean onUnhandledMessage(int command, Object param) {
		switch(command) {
		case COMMAND_RESTART_APP:
			restartApp();
			return true;
		}
		return false;
	}

	private void restartApp() {
		Intent restartIntent =
			Intent.makeRestartActivityTask(
				getPackageManager().getLaunchIntentForPackage(
					getPackageName()
				).getComponent()
			);
		restartIntent.setPackage(getPackageName());
		startActivity(restartIntent);
	}

	// Called from native code, see android_main.cpp
	public void startServer(String[] arguments) {
		synchronized(serverServiceMonitor) {
			if(serverServiceMessenger != null) {
				return;
			}
			Intent startIntent = ServerService.createStartIntent(this, arguments);
			ContextCompat.startForegroundService(this, startIntent);
			bindService(startIntent, serverServiceConnection, 0);
		}
	}

	// Called from native code, see android_main.cpp
	public void executeCommand(String command) {
		synchronized(serverServiceMonitor) {
			if(serverServiceMessenger == null) {
				return;
			}
			try {
				serverServiceMessenger.send(ServerService.createExecuteCommandMessage(command));
			} catch (RemoteException e) {
				// Connection broken
				unbindService(serverServiceConnection);
			}
		}
	}

	// Called from native code, see android_main.cpp
	public boolean isServerRunning() {
		synchronized(serverServiceMonitor) {
			return serverServiceMessenger != null;
		}
	}
}
