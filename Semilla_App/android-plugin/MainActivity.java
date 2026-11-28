package gt.edu.url.semilla;

import android.os.Bundle;
import com.getcapacitor.BridgeActivity;

public class MainActivity extends BridgeActivity {
    @Override
    public void onCreate(Bundle savedInstanceState) {
        registerPlugin(SemillaWifiPlugin.class);
        super.onCreate(savedInstanceState);
    }
}
