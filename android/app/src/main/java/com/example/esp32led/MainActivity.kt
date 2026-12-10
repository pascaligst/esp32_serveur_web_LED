package com.example.esp32led

import android.annotation.SuppressLint
import android.content.Context
import android.content.Intent
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.os.Build
import android.os.Bundle
import android.provider.Settings
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import kotlin.concurrent.thread

class MainActivity : AppCompatActivity() {

    private lateinit var etSsid: EditText
    private lateinit var etPass: EditText
    private lateinit var etIp: EditText
    private lateinit var tvProvisionStatus: TextView
    private lateinit var tvStatus: TextView

    @SuppressLint("SetTextI18n")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        etSsid = findViewById(R.id.etSsid)
        etPass = findViewById(R.id.etPass)
        etIp = findViewById(R.id.etIp)
        tvProvisionStatus = findViewById(R.id.tvProvisionStatus)
        tvStatus = findViewById(R.id.tvStatus)

        findViewById<Button>(R.id.btnOpenWifi).setOnClickListener { openWifiSettings() }
        findViewById<Button>(R.id.btnSend).setOnClickListener { sendCredentials() }
        findViewById<Button>(R.id.btnOn).setOnClickListener { controlLed("on") }
        findViewById<Button>(R.id.btnOff).setOnClickListener { controlLed("off") }
        findViewById<Button>(R.id.btnStatus).setOnClickListener { refreshStatus() }
    }

    private fun openWifiSettings() {
        val intent = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            Intent(Settings.Panel.ACTION_WIFI)
        } else {
            Intent(Settings.ACTION_WIFI_SETTINGS)
        }
        startActivity(intent)
        Toast.makeText(
            this,
            "Connectez-vous au reseau \"ESP32-Setup\" (mot de passe : 12345678)",
            Toast.LENGTH_LONG
        ).show()
    }

    private fun sendCredentials() {
        val ssid = etSsid.text.toString().trim()
        val pass = etPass.text.toString()
        if (ssid.isEmpty()) {
            tvProvisionStatus.text = "Veuillez saisir le SSID du reseau WiFi."
            return
        }
        tvProvisionStatus.text = "Envoi des identifiants a l'ESP32..."

        thread {
            try {
                val body = "ssid=${urlEncode(ssid)}&pass=${urlEncode(pass)}"
                val response = httpPost("http://192.168.94.1/configure", body)
                runOnUiThread {
                    if (response.optBoolean("ok", false)) {
                        tvProvisionStatus.text = "Identifiants acceptes. Connexion en cours..."
                        waitForConnection(0)
                    } else {
                        tvProvisionStatus.text =
                            "Echec : ${response.optString("error", "erreur inconnue")}"
                    }
                }
            } catch (e: Exception) {
                runOnUiThread {
                    tvProvisionStatus.text =
                        "Impossible de joindre l'ESP32. Verifiez que le telephone est connecte au reseau \"ESP32-Setup\"."
                }
            }
        }
    }

    private fun waitForConnection(attempt: Int) {
        if (attempt >= 12) {
            runOnUiThread {
                tvProvisionStatus.text =
                    "L'ESP32 n'a pas reussi a se connecter. Verifiez le SSID/mot de passe et reessayez."
            }
            return
        }
        thread {
            try {
                Thread.sleep(2000)
                val status = httpGet("http://192.168.94.1/status")
                val connected = status.optBoolean("connected", false)
                val ip = status.optString("ip", "")
                runOnUiThread {
                    if (connected && ip.isNotEmpty()) {
                        etIp.setText(ip)
                        tvProvisionStatus.text =
                            "ESP32 connecte ! Rejoignez le meme reseau WiFi sur le telephone, " +
                                "puis pilotez la LED a l'adresse http://$ip"
                    } else {
                        tvProvisionStatus.text =
                            "Connexion de l'ESP32 au reseau... (${attempt + 1}/12)"
                        waitForConnection(attempt + 1)
                    }
                }
            } catch (e: Exception) {
                waitForConnection(attempt + 1)
            }
        }
    }

    private fun controlLed(state: String) {
        val ip = etIp.text.toString().trim()
        if (ip.isEmpty()) {
            tvStatus.text = "Saisissez d'abord l'adresse IP de l'ESP32."
            return
        }
        thread {
            try {
                val response = httpGet("http://$ip/led?state=$state")
                val led = response.optBoolean("led", false)
                runOnUiThread {
                    tvStatus.text = if (led) "LED ALLUMEE" else "LED ETEINTE"
                }
            } catch (e: Exception) {
                runOnUiThread {
                    tvStatus.text = "Impossible de joindre l'ESP32 a l'adresse $ip."
                }
            }
        }
    }

    private fun refreshStatus() {
        val ip = etIp.text.toString().trim()
        if (ip.isEmpty()) {
            tvStatus.text = "Saisissez d'abord l'adresse IP de l'ESP32."
            return
        }
        thread {
            try {
                val status = httpGet("http://$ip/status")
                val led = status.optBoolean("led", false)
                val ssid = status.optString("ssid", "")
                runOnUiThread {
                    tvStatus.text = (if (led) "LED ALLUMEE" else "LED ETEINTE") + " | Reseau : $ssid"
                }
            } catch (e: Exception) {
                runOnUiThread {
                    tvStatus.text = "Impossible de joindre l'ESP32 a l'adresse $ip."
                }
            }
        }
    }

    /* ------------------------- Requete HTTP ------------------------- */

    private fun currentWifiNetwork(): Network? {
        val cm = getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
        return cm.allNetworks.firstOrNull { network ->
            val caps = cm.getNetworkCapabilities(network)
            caps?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true
        }
    }

    private fun openHttp(url: String): HttpURLConnection {
        val network = currentWifiNetwork()
        return if (network != null) {
            network.openConnection(URL(url)) as HttpURLConnection
        } else {
            URL(url).openConnection() as HttpURLConnection
        }
    }

    private fun httpGet(url: String): JSONObject {
        val connection = openHttp(url)
        return try {
            connection.requestMethod = "GET"
            connection.connectTimeout = 5000
            connection.readTimeout = 5000
            JSONObject(connection.inputStream.bufferedReader().use { it.readText() })
        } finally {
            connection.disconnect()
        }
    }

    private fun httpPost(url: String, body: String): JSONObject {
        val connection = openHttp(url)
        return try {
            connection.requestMethod = "POST"
            connection.connectTimeout = 5000
            connection.readTimeout = 10000
            connection.doOutput = true
            connection.setRequestProperty("Content-Type", "application/x-www-form-urlencoded")
            connection.outputStream.use { it.write(body.toByteArray()) }
            JSONObject(connection.inputStream.bufferedReader().use { it.readText() })
        } finally {
            connection.disconnect()
        }
    }

    private fun urlEncode(value: String): String =
        java.net.URLEncoder.encode(value, "UTF-8")
}
