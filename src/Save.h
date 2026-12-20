#pragma once
#include <string>

class SaveStore {
  public:
    explicit SaveStore(std::string directory);
    int read();
    void write(int deaths);

  private:
    std::string keyFile, saveFile;
};
