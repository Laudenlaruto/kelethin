package faydark.champions;

import android.content.Intent;
import android.content.pm.ApplicationInfo;
import org.libsdl.app.SDLActivity;

/** SDL does everything; here is only what has to be said in Java. */
public class Kelethin extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL3", "main" };
    }

    /** For tests: adb shell am start -n faydark.champions/.Kelethin --es args "--level|kelethin". Only in a build for tests: any app can send this. */
    @Override
    protected String[] getArguments() {
        String args = getIntent().getStringExtra("args");
        boolean tests = (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0;
        return tests && args != null ? args.split("\\|") : new String[0];
    }

    /** The chosen image of the disc may still be read after a restart. */
    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        if (data != null && data.getData() != null) {
            try {
                getContentResolver().takePersistableUriPermission(data.getData(), Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (SecurityException e) {
                // this source does not offer it: the player chooses again next time
            }
        }
        super.onActivityResult(request, result, data);
    }
}
