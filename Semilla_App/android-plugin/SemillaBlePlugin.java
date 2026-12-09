package gt.edu.url.semilla;

import android.Manifest;
import android.annotation.SuppressLint;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;

import com.getcapacitor.JSObject;
import com.getcapacitor.PermissionState;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import com.getcapacitor.annotation.Permission;
import com.getcapacitor.annotation.PermissionCallback;

import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.UUID;

@CapacitorPlugin(
    name = "SemillaBle",
    permissions = {
        @Permission(alias = "ble", strings = {
            Manifest.permission.BLUETOOTH_SCAN,
            Manifest.permission.BLUETOOTH_CONNECT
        }),
        @Permission(alias = "location", strings = {
            Manifest.permission.ACCESS_FINE_LOCATION
        })
    }
)
public class SemillaBlePlugin extends Plugin {
    private static final UUID SVC_UUID = UUID.fromString("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
    private static final UUID RX_UUID  = UUID.fromString("6E400002-B5A3-F393-E0A9-E50E24DCCA9E");
    private static final UUID TX_UUID  = UUID.fromString("6E400003-B5A3-F393-E0A9-E50E24DCCA9E");
    private static final UUID CCCD_UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");

    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic rxChar;
    private PluginCall pendingConnectCall;
    private String connectedDevName = "Semilla-BLE";
    private final StringBuilder rxBuffer = new StringBuilder();
    private final Handler mainHandler = new Handler(Looper.getMainLooper());

    @PluginMethod
    public void connect(PluginCall call) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            if (getPermissionState("ble") != PermissionState.GRANTED) {
                requestPermissionForAlias("ble", call, "blePermsCallback");
                return;
            }
        } else {
            if (getPermissionState("location") != PermissionState.GRANTED) {
                requestPermissionForAlias("location", call, "blePermsCallback");
                return;
            }
        }
        startBleScan(call);
    }

    @PermissionCallback
    private void blePermsCallback(PluginCall call) {
        startBleScan(call);
    }

    @SuppressLint("MissingPermission")
    private void startBleScan(PluginCall call) {
        BluetoothManager bm = (BluetoothManager) getContext().getSystemService(Context.BLUETOOTH_SERVICE);
        BluetoothAdapter adapter = (bm != null) ? bm.getAdapter() : null;
        if (adapter == null || !adapter.isEnabled()) {
            JSObject r = new JSObject();
            r.put("connected", false);
            r.put("message", "Enciende el Bluetooth de tu telefono para conectar con Semilla.");
            call.resolve(r);
            return;
        }

        if (gatt != null) {
            try { gatt.close(); } catch (Exception ignored) {}
            gatt = null;
        }

        BluetoothLeScanner scanner = adapter.getBluetoothLeScanner();
        if (scanner == null) {
            JSObject r = new JSObject();
            r.put("connected", false);
            r.put("message", "Escaner BLE no disponible.");
            call.resolve(r);
            return;
        }

        pendingConnectCall = call;
        final boolean[] found = { false };

        ScanCallback scanCb = new ScanCallback() {
            @Override
            public void onScanResult(int callbackType, ScanResult result) {
                if (found[0]) return;
                BluetoothDevice dev = result.getDevice();
                if (dev == null) return;
                found[0] = true;
                try { scanner.stopScan(this); } catch (Exception ignored) {}
                connectToDevice(dev);
            }
        };

        ScanFilter filter = new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SVC_UUID)).build();
        ScanSettings settings = new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build();
        scanner.startScan(Collections.singletonList(filter), settings, scanCb);

        mainHandler.postDelayed(() -> {
            if (!found[0]) {
                try { scanner.stopScan(scanCb); } catch (Exception ignored) {}
                if (pendingConnectCall != null) {
                    JSObject r = new JSObject();
                    r.put("connected", false);
                    r.put("message", "No se encontro ningun nodo Semilla por Bluetooth cerca.");
                    pendingConnectCall.resolve(r);
                    pendingConnectCall = null;
                }
            }
        }, 7000);
    }

    @SuppressLint("MissingPermission")
    private void connectToDevice(BluetoothDevice dev) {
        connectedDevName = (dev.getName() != null) ? dev.getName() : "Semilla-BLE";
        gatt = dev.connectGatt(getContext(), false, new BluetoothGattCallback() {
            @Override
            public void onConnectionStateChange(BluetoothGatt g, int status, int newState) {
                if (newState == BluetoothProfile.STATE_CONNECTED) {
                    g.requestMtu(512);
                } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                    rxChar = null;
                    notifyListeners("bleDisconnected", new JSObject());
                    if (pendingConnectCall != null) {
                        JSObject r = new JSObject();
                        r.put("connected", false);
                        r.put("message", "Conexion BLE interrumpida.");
                        pendingConnectCall.resolve(r);
                        pendingConnectCall = null;
                    }
                }
            }

            @Override
            public void onMtuChanged(BluetoothGatt g, int mtu, int status) {
                g.discoverServices();
            }

            @Override
            public void onServicesDiscovered(BluetoothGatt g, int status) {
                BluetoothGattService svc = g.getService(SVC_UUID);
                if (svc == null) {
                    if (pendingConnectCall != null) {
                        JSObject r = new JSObject();
                        r.put("connected", false);
                        r.put("message", "Servicio BLE Semilla no encontrado.");
                        pendingConnectCall.resolve(r);
                        pendingConnectCall = null;
                    }
                    return;
                }
                rxChar = svc.getCharacteristic(RX_UUID);
                BluetoothGattCharacteristic txChar = svc.getCharacteristic(TX_UUID);
                boolean waitingDescriptor = false;
                if (txChar != null) {
                    g.setCharacteristicNotification(txChar, true);
                    BluetoothGattDescriptor desc = txChar.getDescriptor(CCCD_UUID);
                    if (desc != null) {
                        desc.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
                        waitingDescriptor = g.writeDescriptor(desc);
                    }
                }
                if (!waitingDescriptor && pendingConnectCall != null) {
                    JSObject r = new JSObject();
                    r.put("connected", true);
                    r.put("name", connectedDevName);
                    pendingConnectCall.resolve(r);
                    pendingConnectCall = null;
                }
            }

            @Override
            public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor descriptor, int status) {
                if (pendingConnectCall != null) {
                    JSObject r = new JSObject();
                    r.put("connected", true);
                    r.put("name", connectedDevName);
                    pendingConnectCall.resolve(r);
                    pendingConnectCall = null;
                }
            }

            @Override
            public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic ch) {
                byte[] val = ch.getValue();
                if (val == null) return;
                String chunk = new String(val, StandardCharsets.UTF_8);
                synchronized (rxBuffer) {
                    rxBuffer.append(chunk);
                    int nl;
                    while ((nl = rxBuffer.indexOf("\n")) >= 0) {
                        String line = rxBuffer.substring(0, nl);
                        rxBuffer.delete(0, nl + 1);
                        JSObject ev = new JSObject();
                        ev.put("line", line);
                        notifyListeners("bleLine", ev);
                    }
                }
            }
        });
    }

    @SuppressLint("MissingPermission")
    @PluginMethod
    public void write(PluginCall call) {
        String data = call.getString("data", "");
        if (gatt == null || rxChar == null) {
            call.reject("BLE no conectado");
            return;
        }
        byte[] bytes = data.getBytes(StandardCharsets.UTF_8);
        int off = 0;
        while (off < bytes.length) {
            int len = Math.min(180, bytes.length - off);
            byte[] slice = new byte[len];
            System.arraycopy(bytes, off, slice, 0, len);
            rxChar.setValue(slice);
            rxChar.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE);
            gatt.writeCharacteristic(rxChar);
            off += len;
            try { Thread.sleep(12); } catch (InterruptedException ignored) {}
        }
        JSObject r = new JSObject();
        r.put("ok", true);
        call.resolve(r);
    }

    @SuppressLint("MissingPermission")
    @PluginMethod
    public void disconnect(PluginCall call) {
        if (gatt != null) {
            try { gatt.disconnect(); gatt.close(); } catch (Exception ignored) {}
            gatt = null;
        }
        rxChar = null;
        JSObject r = new JSObject();
        r.put("ok", true);
        call.resolve(r);
    }
}
