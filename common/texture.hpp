#pragma once

#include <glm/glm.hpp>
#include <string>

class Texture {
public:
    unsigned int ID;

    Texture(const std::string& path);
    ~Texture();

    void bind(unsigned int unit = 0) const;
    void unbind() const;

private:
    int width, height, nrChannels;
};
