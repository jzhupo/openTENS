#if defined(OPENTENS_USE_ESP32_ARDUINO)

#include <utility>

#include <WiFi.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

#include "channel.hpp"

typedef struct {
	std::string name;
	size_t size;
} pulseFile_t;

static std::vector<pulseFile_t> pulse_files;

// Web接口
static AsyncWebServer server(80);

const Waveform_t *randomizeWaveform(void) {
	if (pulse_files.empty()) {
		return nullptr;
	}
	const pulseFile_t &file = pulse_files[random(static_cast<long>(pulse_files.size()))];
	File input = LittleFS.open(("/" + file.name).c_str(), "r");
	if (!input) {
		return nullptr;
	}
	if (input.size() > WAVEFORM_MAX_STRING_LENGTH) {
		input.close();
		return nullptr;
	}
	std::string content;
	uint8_t chunk[512];
	while (input.available()) {
		const int read_bytes = input.read(chunk, sizeof(chunk));
		if (read_bytes <= 0 || static_cast<size_t>(read_bytes) > WAVEFORM_MAX_STRING_LENGTH - content.size()) {
			input.close();
			return nullptr;
		}
		content.append(reinterpret_cast<const char *>(chunk), static_cast<size_t>(read_bytes));
	}
	input.close();
	return parseWaveform(&waveform_x, content.c_str()) ? &waveform_x : nullptr;
}

void setupESP32(void) {
	// LittleFS
	LittleFS.begin(true);
	std::vector<pulseFile_t> files;
	File root = LittleFS.open("/");
	if (root && root.isDirectory()) {
		for (File file = root.openNextFile(); file; file = root.openNextFile()) {
			String name = file.name();
			if (name.startsWith("/")) {
				name = name.substring(1);
			}
			if (!file.isDirectory() && name.endsWith(".pulse")) {
				files.push_back({name.c_str(), file.size()});
			}
		}
	}
	pulse_files = std::move(files);

	// STA模式WiFi
	String sta_ssid;
	String sta_password;
	if (LittleFS.exists("/wifi_ssid.txt")) {
		File ssid_file = LittleFS.open("/wifi_ssid.txt", "r");
		if (ssid_file) {
			String temp = ssid_file.readStringUntil('\n');
			temp.trim();
			if (temp.length() > 0U) {
				sta_ssid = temp;
			}
			ssid_file.close();
		}
	}
	if (LittleFS.exists("/wifi_password.txt")) {
		File password_file = LittleFS.open("/wifi_password.txt", "r");
		if (password_file) {
			String temp = password_file.readStringUntil('\n');
			temp.trim();
			if (temp.length() > 0U) {
				sta_password = temp;
			}
			password_file.close();
		}
	}
	bool wifi_connected = false;
	if (sta_ssid.length() > 0U) {
		WiFi.mode(WIFI_STA);
		WiFi.begin(sta_ssid.c_str(), sta_password.c_str());
		const uint32_t sta_start_ms = millis();
		while (millis() - sta_start_ms < 30000) {
			if (WiFi.status() == WL_CONNECTED) {
				wifi_connected = true;
				break;
			}
			delay(500);
		}
	}
	// AP模式连接WiFi
	if (!wifi_connected) {
		if (sta_ssid.length() > 0U) {
			WiFi.disconnect();
		}
		WiFi.mode(WIFI_AP);
		WiFi.softAP("openTENS", "openTENS");
		wifi_connected = true;
	}
#if defined(ARDUINO_ESP32C3_DEV) || defined(ARDUINO_LOLIN_C3_MINI)
	if (wifi_connected) {
		// 限制发射功率 8.5dBm
		WiFi.setTxPower(WIFI_POWER_8_5dBm);
	}
#endif

	// 注册Web服务器路由
	server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
		const char *filename = "/index.html";
		if (LittleFS.exists(filename)) {
			request->send(LittleFS, filename, "text/html");
		} else {
			request->send(404, "text/plain", "Error: index.html not found in LittleFS!");
		}
	});

	server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
		String json;
		json.reserve(1024 + channel_A.raw_waveform.length() + channel_B.raw_waveform.length());
		json = "{\"channel_A\":{\"running\":";
		json += channel_A.running ? "true" : "false";
		json += ",\"random\":";
		json += channel_A.random ? "true" : "false";
		json += ",\"intensity\":";
		json += channel_A.global_intensity;
		json += ",\"waveform\":\"";
		json += channel_A.raw_waveform;
		json += "\",\"mirror\":";
		json += (channel_A.mirror != nullptr) ? "true" : "false";
		json += "},\"channel_B\":{\"running\":";
		json += channel_B.running ? "true" : "false";
		json += ",\"random\":";
		json += channel_B.random ? "true" : "false";
		json += ",\"intensity\":";
		json += channel_B.global_intensity;
		json += ",\"waveform\":\"";
		json += channel_B.raw_waveform;
		json += "\"}}";
		request->send(200, "application/json", json);
	});

	server.on("/control", HTTP_POST,
		[](AsyncWebServerRequest *request){
			// 除了读取 body 以外的控制逻辑
			const AsyncWebParameter* param_channel = request->getParam("channel");
			if (param_channel == nullptr) {
				request->send(400, "text/plain", "Missing channel parameter");
				return;
			}
			const AsyncWebParameter* param_action = request->getParam("action");
			if (param_action == nullptr) {
				request->send(400, "text/plain", "Missing action parameter");
				return;
			}
			Channel_t *channel = getChannelByKey(param_channel->value().c_str());
			if (channel == nullptr) {
				request->send(400, "text/plain", "Invalid channel parameter");
				return;
			}
			const String action = param_action->value();
			if (action == "start") {
				// 波形启动
				if (request->contentLength() > WAVEFORM_MAX_STRING_LENGTH) {
					request->send(413, "text/plain", "Oversized waveform body");
					return;
				}
				if (!channel->random && request->_tempObject == nullptr) {
					request->send(400, "text/plain", "Missing waveform body");
					return;
				}
				xSemaphoreTake(waveform_mutex, portMAX_DELAY);
				const char *waveform_string = channel->random ? nullptr : static_cast<char *>(request->_tempObject);
				const bool success = handleStart(channel, waveform_string);
				xSemaphoreGive(waveform_mutex);
				if (!success) {
					request->send(400, "text/plain", "Failed to start channel");
					return;
				}
			} else if (action == "random" || action == "mirror") {
				const AsyncWebParameter* param_enable = request->getParam("enable");
				if (param_enable == nullptr) {
					request->send(400, "text/plain", "Missing enable parameter");
					return;
				}
				bool enable;
				if (param_enable->value() == "1") {
					enable = true;
				} else if (param_enable->value() == "0") {
					enable = false;
				} else {
					request->send(400, "text/plain", "Invalid enable parameter");
					return;
				}
				xSemaphoreTake(waveform_mutex, portMAX_DELAY);
				const bool success = action == "random" ? handleRandomPlay(channel, enable) : handleMirror(enable);
				xSemaphoreGive(waveform_mutex);
				if (!success) {
					request->send(400, "text/plain", action == "random" ? "Failed to control random playback" : "Failed to mirror channel");
					return;
				}
			} else if (action == "stop") {
				// 波形停止
				handleStop(channel);
			} else if (action == "plus") {
				// 强度增加
				handleIntensity(channel, true);
			} else if (action == "minus") {
				// 强度减少
				handleIntensity(channel, false);
			} else {
				request->send(400, "text/plain", "Invalid action parameter");
				return;
			}
			request->send(200, "text/plain", "OK");
		},
		nullptr, // FileUpload 处理器，这里不需要，传 nullptr
		[](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
			// body 数据块处理器：用于异步、分段接收超长 POST 数据
			// 首次接收数据时，在 request 上附加一个空的 body 参数
			if (index == 0U) {
				if (total > WAVEFORM_MAX_STRING_LENGTH) {
					return;
				}
				request->_tempObject = malloc(total + 1);
				if (request->_tempObject != nullptr) {
					static_cast<char *>(request->_tempObject)[total] = '\0';
				}
			}
			if ((request->_tempObject != nullptr) && (len > 0U)) {
				memcpy(static_cast<char *>(request->_tempObject) + index, data, len);
			}
		}
	);

	server.on("/list", HTTP_GET, [](AsyncWebServerRequest *request){
		String json = "[";
		bool first = true;
		for (size_t i = 0U; i < pulse_files.size(); ++i) {
			const pulseFile_t &file = pulse_files[i];
			if (!first) {
				json += ",";
			}
			json += "{\"name\":\"" + String(file.name.c_str()) + "\",\"size\":" + String(file.size) + "}";
			first = false;
		}
		json += "]";
		request->send(200, "application/json", json);
	});

	server.on("/pulse", HTTP_GET, [](AsyncWebServerRequest *request){
		const AsyncWebParameter* pName = request->getParam("name");
		if (pName == nullptr) {
			request->send(400, "text/plain", "Missing file parameter");
			return;
		}
		String path = pName->value();
		if ((path.length() != strlen(path.c_str())) || (path.length() <= 6U) || !path.endsWith(".pulse")) {
			request->send(400, "text/plain", "Invalid pulse name");
			return;
		}
		if (!path.startsWith("/")) {
			path = "/" + path;
		}

		if (LittleFS.exists(path)) {
			request->send(LittleFS, path, "text/plain");
		} else {
			request->send(404, "text/plain", "File not found");
		}
	});

	server.begin();
}

void setup(void) {
	waveform_mutex = xSemaphoreCreateMutex();
	configASSERT(waveform_mutex != nullptr);
	setupGPIO(nullptr);
	setupGPIO(&channel_A);
	setupGPIO(&channel_B);
	setupTimer(&channel_A, &onTimerChA);
	setupTimer(&channel_B, &onTimerChB);
	setupESP32();
}

void loop(void) {
	randomPlayLoop(&channel_A);
	randomPlayLoop(&channel_B);
	updatePinOutput(LED_PIN, !channel_A.running && !channel_B.running);
	delay(portTICK_PERIOD_MS);
}

#endif//OPENTENS_USE_ESP32_ARDUINO
