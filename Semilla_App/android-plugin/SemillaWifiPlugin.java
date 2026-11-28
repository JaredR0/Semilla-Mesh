package gt.edu.url.semilla;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.wifi.WifiNetworkSpecifier;
import android.os.Build;
import android.os.PatternMatcher;

import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;

@CapacitorPlugin(name = "SemillaWifi")
public class SemillaWifiPlugin extends Plugin {
    private ConnectivityManager.NetworkCallback activeCallback = null;

    @PluginMethod
    public void connect(PluginCall call) {
        String prefix = call.getString("prefix", "Semilla-");
        String password = call.getString("password", "landivar2026");

        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q) {
            JSObject ret = new JSObject();
            ret.put("connected", false);
            ret.put("message", "Android < 10: conectate manualmente al Wi-Fi Semilla-X");
            call.resolve(ret);
            return;
        }

        ConnectivityManager cm = (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
        if (cm == null) {
            call.reject("ConnectivityManager no disponible");
            return;
        }

        if (activeCallback != null) {
            try { cm.unregisterNetworkCallback(activeCallback); } catch (Exception ignored) {}
            activeCallback = null;
        }

        WifiNetworkSpecifier specifier = new WifiNetworkSpecifier.Builder()
            .setSsidPattern(new PatternMatcher(prefix, PatternMatcher.PATTERN_PREFIX))
            .setWpa2Passphrase(password)
            .build();

        NetworkRequest request = new NetworkRequest.Builder()
            .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
            .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
            .setNetworkSpecifier(specifier)
            .build();

        call.setKeepAlive(false);
        final boolean[] settled = { false };

        activeCallback = new ConnectivityManager.NetworkCallback() {
            @Override
            public void onAvailable(Network network) {
                // Enlaza el trafico HTTP de la App al Wi-Fi local del ESP32
                // incluso si el celular tiene datos moviles 4G/5G encendidos!
                cm.bindProcessToNetwork(network);
                if (!settled[0]) {
                    settled[0] = true;
                    JSObject ret = new JSObject();
                    ret.put("connected", true);
                    call.resolve(ret);
                }
            }

            @Override
            public void onUnavailable() {
                if (!settled[0]) {
                    settled[0] = true;
                    JSObject ret = new JSObject();
                    ret.put("connected", false);
                    ret.put("message", "No se selecciono o no se encontro ninguna red Semilla-*");
                    call.resolve(ret);
                }
            }

            @Override
            public void onLost(Network network) {
                cm.bindProcessToNetwork(null);
            }
        };

        cm.requestNetwork(request, activeCallback);
    }

    @PluginMethod
    public void disconnect(PluginCall call) {
        ConnectivityManager cm = (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
        if (cm != null) {
            cm.bindProcessToNetwork(null);
            if (activeCallback != null) {
                try { cm.unregisterNetworkCallback(activeCallback); } catch (Exception ignored) {}
                activeCallback = null;
            }
        }
        JSObject ret = new JSObject();
        ret.put("disconnected", true);
        call.resolve(ret);
    }
}
