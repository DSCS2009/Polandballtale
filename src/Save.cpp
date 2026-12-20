#include "Game.h"
#include "Save.h"
#include <aes.h>
#include <gcm.h>
#include <osrng.h>
#include <json/json.h>
#include <memory>
#include <stdexcept>

int DiedTime = 0;
namespace {
using CryptoPP::byte;
constexpr size_t keyBytes = 32, nonceBytes = 12, tagBytes = 16;
std::unique_ptr<SaveStore> store;
using FileData = std::unique_ptr<void, decltype(&SDL_free)>;

void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid or unreadable beta save");
}
bool exists(const string& name) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(name.c_str(), &info);
}
void atomicWrite(const string& name, const void* data, size_t size) {
    const string temp = name + ".tmp";
    check(SDL_SaveFile(temp.c_str(), data, size), "Write save");
    check(SDL_RenamePath(temp.c_str(), name.c_str()), "Replace save");
}
string readBounded(const string& name) {
    SDL_PathInfo info{};
    require(SDL_GetPathInfo(name.c_str(), &info) && info.type == SDL_PATHTYPE_FILE && info.size > 0 &&
            info.size <= 4096);
    size_t size = 0;
    FileData data(SDL_LoadFile(name.c_str(), &size), SDL_free);
    require(data && size == info.size);
    return {static_cast<const char*>(data.get()), size};
}
CryptoPP::SecByteBlock readKey(const string& name) {
    const auto key = readBounded(name);
    require(key.size() == keyBytes);
    return CryptoPP::SecByteBlock(reinterpret_cast<const byte*>(key.data()), key.size());
}
} // namespace

SaveStore::SaveStore(string directory)
    : keyFile(directory + "beta.key"), saveFile(directory + "beta.win") {}

int SaveStore::read() {
    if (!exists(saveFile)) return 0;
    const auto key = readKey(keyFile);
    const string data = readBounded(saveFile);
    require(data.size() > nonceBytes + tagBytes);
    const auto* bytes = reinterpret_cast<const byte*>(data.data());
    const size_t length = data.size() - nonceBytes - tagBytes;
    string plain(length, '\0');
    CryptoPP::GCM<CryptoPP::AES>::Decryption cipher;
    cipher.SetKeyWithIV(key, key.size(), bytes, nonceBytes);
    require(cipher.DecryptAndVerify(reinterpret_cast<byte*>(plain.data()), bytes + nonceBytes + length,
                                    tagBytes, bytes, nonceBytes, nullptr, 0, bytes + nonceBytes,
                                    length));
    Json::Value root;
    Json::CharReaderBuilder builder;
    builder["failIfExtra"] = true;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    require(reader->parse(plain.data(), plain.data() + plain.size(), &root, nullptr));
    require(root.isObject() && root["DiedTime"].isInt());
    const int n = root["DiedTime"].asInt();
    require(n >= 0 && n <= 100000);
    return n;
}
void SaveStore::write(int deaths) {
    require(deaths >= 0 && deaths <= 100000);
    if (!exists(keyFile)) {
        require(!exists(saveFile));
        CryptoPP::SecByteBlock fresh(keyBytes);
        CryptoPP::OS_GenerateRandomBlock(false, fresh, fresh.size());
        atomicWrite(keyFile, fresh.data(), fresh.size());
    }
    const auto key = readKey(keyFile);
    Json::Value root;
    root["DiedTime"] = deaths;
    const auto text = Json::writeString(Json::StreamWriterBuilder(), root);
    vector<byte> data(nonceBytes + text.size() + tagBytes);
    CryptoPP::OS_GenerateRandomBlock(false, data.data(), nonceBytes);
    CryptoPP::GCM<CryptoPP::AES>::Encryption cipher;
    cipher.SetKeyWithIV(key, key.size(), data.data(), nonceBytes);
    cipher.EncryptAndAuthenticate(data.data() + nonceBytes, data.data() + nonceBytes + text.size(),
                                  tagBytes, data.data(), nonceBytes, nullptr, 0,
                                  reinterpret_cast<const byte*>(text.data()), text.size());
    atomicWrite(saveFile, data.data(), data.size());
}
void initSave() {
    try {
        FileData path(SDL_GetPrefPath("DSCS2009", "Polandballtale"), SDL_free);
        check(bool(path), "Get preferences path");
        auto candidate = std::make_unique<SaveStore>(static_cast<const char*>(path.get()));
        DiedTime = candidate->read();
        store = std::move(candidate);
    } catch (const std::exception& e) {
        SDL_Log("Saving disabled to preserve existing files: %s", e.what());
    }
}
void saveDeaths() {
    DiedTime = min(100000, DiedTime + 1);
    if (!store) return;
    try {
        store->write(DiedTime);
    } catch (const std::exception& e) {
        SDL_Log("Save failed: %s", e.what());
    }
}
