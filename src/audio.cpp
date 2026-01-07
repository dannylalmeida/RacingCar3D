#include "../common/audio.hpp"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <fstream>
#include <cstring>

AudioManager::AudioManager()
    : device(nullptr), context(nullptr), initialized(false), 
      masterVolume(1.0f), currentEnginePitch(1.0f),
      engineSoundName("engine"), backgroundMusicName("background") {
}

AudioManager::~AudioManager() {
    cleanup();
}

bool AudioManager::init() {
    if (initialized) {
        return true;
    }
    
    // Abre o dispositivo de áudio padrão
    device = alcOpenDevice(nullptr);
    if (!device) {
        std::cerr << "Erro: Não foi possível abrir o dispositivo de áudio" << std::endl;
        return false;
    }
    
#ifdef OPENAL_AVAILABLE
    // Cria o contexto
    context = alcCreateContext(device, nullptr);
    if (!context) {
        std::cerr << "Erro: Não foi possível criar o contexto de áudio" << std::endl;
        alcCloseDevice(device);
        device = nullptr;
        return false;
    }
    
    // Ativa o contexto
    if (!alcMakeContextCurrent(context)) {
        std::cerr << "Erro: Não foi possível ativar o contexto de áudio" << std::endl;
        alcDestroyContext(context);
        alcCloseDevice(device);
        context = nullptr;
        device = nullptr;
        return false;
    }
    
    // Define a distância de referência para atenuação (em unidades do jogo)
    alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
    
    initialized = true;
    std::cout << "Sistema de áudio inicializado com sucesso" << std::endl;
    
    // Tenta carregar arquivos de áudio primeiro, se não existirem, usa sons sintetizados
    bool loadedFiles = false;
    
    // Tenta carregar arquivos de áudio personalizados
    if (loadSound("engine", "assets/audio/engine.wav")) {
        engineSoundName = "engine";
        loadedFiles = true;
    }
    if (loadSound("collision", "assets/audio/crashSound.wav")) {
        loadedFiles = true;
    }
    if (loadSound("ignition", "assets/audio/carIgnition.wav")) {
        loadedFiles = true;
    }
    if (loadSound("driving", "assets/audio/bmwSoundDriving.wav")) {
        loadedFiles = true;
    }
    if (loadSound("gearshift", "assets/audio/gearshift.wav")) {
        loadedFiles = true;
    }
    if (loadSound("finish", "assets/audio/finish.wav")) {
        loadedFiles = true;
    }
    if (loadSound("background", "assets/audio/music.wav")) {
        backgroundMusicName = "background";
        loadedFiles = true;
    }
    
    // Se não carregou arquivos, cria sons sintetizados melhorados
    if (!loadedFiles) {
        std::cout << "Arquivos de áudio não encontrados. Usando sons sintetizados melhorados." << std::endl;
        createBasicSounds();
    } else {
        std::cout << "Arquivos de áudio carregados com sucesso!" << std::endl;
    }
    
    return true;
#else
    return false;
#endif
}

void AudioManager::cleanup() {
    if (!initialized) {
        return;
    }
    
#ifdef OPENAL_AVAILABLE
    // Para e remove todos os sons
    stopAllSounds();
    for (auto& pair : sounds) {
        alDeleteSources(1, &pair.second.source);
        alDeleteBuffers(1, &pair.second.buffer);
    }
    sounds.clear();
    
    // Limpa o contexto
    if (context) {
        alcMakeContextCurrent(nullptr);
        alcDestroyContext(context);
        context = nullptr;
    }
    
    // Fecha o dispositivo
    if (device) {
        alcCloseDevice(device);
        device = nullptr;
    }
#endif
    
    initialized = false;
    std::cout << "Sistema de áudio limpo" << std::endl;
}

void AudioManager::createBasicSounds() {
#ifdef OPENAL_AVAILABLE
    // Cria som de motor (ruído branco filtrado)
    ALuint engineBuffer = createEngineSoundBuffer();
    if (engineBuffer != 0) {
        ALuint engineSource;
        alGenSources(1, &engineSource);
        alSourcei(engineSource, AL_BUFFER, engineBuffer);
        alSourcei(engineSource, AL_LOOPING, AL_TRUE);
        alSourcef(engineSource, AL_GAIN, 0.3f * masterVolume);
        
        sounds[engineSoundName] = {engineSource, engineBuffer, false, 0.3f, true};
    }
    
    // Cria som de colisão (ruído de impacto)
    ALuint collisionBuffer = createCollisionSoundBuffer();
    if (collisionBuffer != 0) {
        ALuint collisionSource;
        alGenSources(1, &collisionSource);
        alSourcei(collisionSource, AL_BUFFER, collisionBuffer);
        alSourcei(collisionSource, AL_LOOPING, AL_FALSE);
        
        sounds["collision"] = {collisionSource, collisionBuffer, false, 0.5f, false};
    }
    
    // Cria som de mudança de marcha
    ALuint gearShiftBuffer = createGearShiftSoundBuffer();
    if (gearShiftBuffer != 0) {
        ALuint gearShiftSource;
        alGenSources(1, &gearShiftSource);
        alSourcei(gearShiftSource, AL_BUFFER, gearShiftBuffer);
        alSourcei(gearShiftSource, AL_LOOPING, AL_FALSE);
        
        sounds["gearshift"] = {gearShiftSource, gearShiftBuffer, false, 0.4f, false};
    }
    
    // Cria som de travagem
    ALuint brakeBuffer = createBrakeSoundBuffer();
    if (brakeBuffer != 0) {
        ALuint brakeSource;
        alGenSources(1, &brakeSource);
        alSourcei(brakeSource, AL_BUFFER, brakeBuffer);
        alSourcei(brakeSource, AL_LOOPING, AL_FALSE);
        
        sounds["brake"] = {brakeSource, brakeBuffer, false, 0.5f, false};
    }
    
    // Cria som de navegação no menu
    ALuint menuNavigateBuffer = createMenuNavigateSoundBuffer();
    if (menuNavigateBuffer != 0) {
        ALuint menuNavigateSource;
        alGenSources(1, &menuNavigateSource);
        alSourcei(menuNavigateSource, AL_BUFFER, menuNavigateBuffer);
        alSourcei(menuNavigateSource, AL_LOOPING, AL_FALSE);
        
        sounds["menu_navigate"] = {menuNavigateSource, menuNavigateBuffer, false, 0.3f, false};
    }
    
    // Cria som de seleção no menu
    ALuint menuSelectBuffer = createMenuSelectSoundBuffer();
    if (menuSelectBuffer != 0) {
        ALuint menuSelectSource;
        alGenSources(1, &menuSelectSource);
        alSourcei(menuSelectSource, AL_BUFFER, menuSelectBuffer);
        alSourcei(menuSelectSource, AL_LOOPING, AL_FALSE);
        
        sounds["menu_select"] = {menuSelectSource, menuSelectBuffer, false, 0.4f, false};
    }
    
    // Cria som de linha de meta
    ALuint finishBuffer = createFinishSoundBuffer();
    if (finishBuffer != 0) {
        ALuint finishSource;
        alGenSources(1, &finishSource);
        alSourcei(finishSource, AL_BUFFER, finishBuffer);
        alSourcei(finishSource, AL_LOOPING, AL_FALSE);
        
        sounds["finish"] = {finishSource, finishBuffer, false, 0.6f, false};
    }
    
    // Cria música de fundo (tom simples e repetitivo)
    ALuint bgBuffer = createBackgroundMusicBuffer();
    if (bgBuffer != 0) {
        ALuint bgSource;
        alGenSources(1, &bgSource);
        alSourcei(bgSource, AL_BUFFER, bgBuffer);
        alSourcei(bgSource, AL_LOOPING, AL_TRUE);
        alSourcef(bgSource, AL_GAIN, 0.2f * masterVolume);
        
        sounds[backgroundMusicName] = {bgSource, bgBuffer, false, 0.2f, true};
    }
#endif
}

ALuint AudioManager::createEngineSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria um som de motor mais harmonioso usando múltiplas frequências suaves
    const int sampleRate = 44100;
    const float duration = 0.5f; // 0.5 segundos (loop)
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    // Gera som de motor mais harmonioso e suave
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float sample = 0.0f;
        
        // Frequências mais harmoniosas (escala musical)
        // Nota fundamental: ~110 Hz (A2) - som mais grave e agradável
        sample += 0.25f * sin(2.0f * M_PI * 110.0f * t);
        // Harmônicos musicais (quinta, oitava)
        sample += 0.15f * sin(2.0f * M_PI * 165.0f * t); // Quinta (3:2)
        sample += 0.12f * sin(2.0f * M_PI * 220.0f * t); // Oitava (2:1)
        sample += 0.08f * sin(2.0f * M_PI * 330.0f * t); // Dupla oitava
        
        // Adiciona um leve ruído filtrado para textura (muito mais suave)
        float noise = ((rand() % 400) / 200.0f - 1.0f) * 0.05f; // Ruído muito reduzido
        sample += noise;
        
        // Aplica envelope suave para evitar clicks
        float envelope = 0.5f + 0.5f * sin(2.0f * M_PI * 0.5f * t); // Envelope suave
        sample *= envelope;
        
        // Normaliza
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f * 0.6f); // Volume reduzido para ser mais suave
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createCollisionSoundBuffer() {
    // Cria som de colisão (ruído de impacto)
    const int sampleRate = 44100;
    const float duration = 0.3f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = 1.0f - (t / duration); // Decaimento exponencial
        // Ruído de impacto
        float sample = ((rand() % 2000) / 1000.0f - 1.0f) * envelope;
        // Adiciona frequências baixas
        sample += 0.3f * sin(2.0f * M_PI * 60.0f * t) * envelope;
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
}

ALuint AudioManager::createGearShiftSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria som de mudança de marcha (clique curto)
    const int sampleRate = 44100;
    const float duration = 0.1f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = exp(-t * 30.0f); // Decaimento rápido
        // Tom agudo curto
        float sample = 0.5f * sin(2.0f * M_PI * 800.0f * t) * envelope;
        sample += 0.3f * sin(2.0f * M_PI * 1200.0f * t) * envelope;
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createFinishSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria som de linha de meta (fanfarra curta)
    const int sampleRate = 44100;
    const float duration = 1.0f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float sample = 0.0f;
        
        // Sequência de tons (fanfarra)
        if (t < 0.2f) {
            sample = 0.3f * sin(2.0f * M_PI * 523.25f * t); // C
        } else if (t < 0.4f) {
            sample = 0.3f * sin(2.0f * M_PI * 659.25f * t); // E
        } else if (t < 0.6f) {
            sample = 0.3f * sin(2.0f * M_PI * 783.99f * t); // G
        } else {
            float envelope = 1.0f - ((t - 0.6f) / 0.4f);
            sample = 0.4f * sin(2.0f * M_PI * 1046.50f * t) * envelope; // C alto
        }
        
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createBackgroundMusicBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria música de fundo mais harmoniosa e suave
    const int sampleRate = 44100;
    const float duration = 8.0f; // 8 segundos de loop (mais longo, menos repetitivo)
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float sample = 0.0f;
        
        // Melodia mais rica e harmoniosa - progressão de acordes melhorada
        float beat = fmod(t, 4.0f); // Cada acorde dura 1 segundo, ciclo de 4 segundos
        
        if (beat < 1.0f) {
            // C maior - mais rico com harmônicos
            sample = 0.1f * sin(2.0f * M_PI * 261.63f * t); // C4
            sample += 0.08f * sin(2.0f * M_PI * 329.63f * t); // E4
            sample += 0.08f * sin(2.0f * M_PI * 392.00f * t); // G4
            sample += 0.05f * sin(2.0f * M_PI * 523.25f * t); // C5 (oitava)
        } else if (beat < 2.0f) {
            // A menor - mais suave
            sample = 0.1f * sin(2.0f * M_PI * 220.00f * t); // A3
            sample += 0.08f * sin(2.0f * M_PI * 261.63f * t); // C4
            sample += 0.08f * sin(2.0f * M_PI * 329.63f * t); // E4
            sample += 0.05f * sin(2.0f * M_PI * 440.00f * t); // A4
        } else if (beat < 3.0f) {
            // F maior
            sample = 0.1f * sin(2.0f * M_PI * 349.23f * t); // F4
            sample += 0.08f * sin(2.0f * M_PI * 440.00f * t); // A4
            sample += 0.08f * sin(2.0f * M_PI * 523.25f * t); // C5
            sample += 0.05f * sin(2.0f * M_PI * 698.46f * t); // F5
        } else {
            // G maior
            sample = 0.1f * sin(2.0f * M_PI * 392.00f * t); // G4
            sample += 0.08f * sin(2.0f * M_PI * 493.88f * t); // B4
            sample += 0.08f * sin(2.0f * M_PI * 587.33f * t); // D5
            sample += 0.05f * sin(2.0f * M_PI * 783.99f * t); // G5
        }
        
        // Linha de baixo mais rica e suave
        float bassPhase = fmod(t, 2.0f);
        if (bassPhase < 1.0f) {
            sample += 0.08f * sin(2.0f * M_PI * 130.81f * t); // C3
        } else {
            sample += 0.08f * sin(2.0f * M_PI * 110.00f * t); // A2 (mais grave)
        }
        
        // Adiciona uma melodia suave no topo (opcional, muito sutil)
        float melodyPhase = fmod(t, 8.0f);
        if (melodyPhase < 2.0f) {
            sample += 0.03f * sin(2.0f * M_PI * 523.25f * t); // C5
        } else if (melodyPhase < 4.0f) {
            sample += 0.03f * sin(2.0f * M_PI * 587.33f * t); // D5
        } else if (melodyPhase < 6.0f) {
            sample += 0.03f * sin(2.0f * M_PI * 659.25f * t); // E5
        } else {
            sample += 0.03f * sin(2.0f * M_PI * 698.46f * t); // F5
        }
        
        // Aplica envelope suave para evitar transições bruscas
        float envelope = 0.8f + 0.2f * sin(2.0f * M_PI * 0.0625f * t); // Envelope mais suave
        sample *= envelope;
        
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f * 0.4f); // Volume mais baixo para música de fundo
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createBrakeSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria som de travagem (ruído de fricção)
    const int sampleRate = 44100;
    const float duration = 0.4f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = 1.0f - (t / duration); // Decaimento
        // Ruído de fricção (frequências médias-altas)
        float sample = 0.0f;
        sample += 0.3f * sin(2.0f * M_PI * 200.0f * t) * envelope;
        sample += 0.2f * sin(2.0f * M_PI * 400.0f * t) * envelope;
        sample += 0.15f * sin(2.0f * M_PI * 600.0f * t) * envelope;
        // Adiciona ruído branco filtrado
        sample += 0.1f * ((rand() % 1000) / 500.0f - 1.0f) * envelope;
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createMenuNavigateSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria som suave de navegação (beep curto e agradável)
    const int sampleRate = 44100;
    const float duration = 0.08f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = exp(-t * 40.0f); // Decaimento rápido
        // Tom agudo suave
        float sample = 0.4f * sin(2.0f * M_PI * 800.0f * t) * envelope;
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createMenuSelectSoundBuffer() {
#ifdef OPENAL_AVAILABLE
    // Cria som de seleção (beep mais grave e confiante)
    const int sampleRate = 44100;
    const float duration = 0.12f;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float envelope = exp(-t * 25.0f); // Decaimento mais lento
        // Tom mais grave e confiante
        float sample = 0.5f * sin(2.0f * M_PI * 400.0f * t) * envelope;
        sample += 0.2f * sin(2.0f * M_PI * 600.0f * t) * envelope;
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    return 0;
#endif
}

ALuint AudioManager::createSimpleSoundBuffer(float frequency, float duration, float frequency2) {
#ifdef OPENAL_AVAILABLE
    const int sampleRate = 44100;
    const int numSamples = static_cast<int>(sampleRate * duration);
    
    std::vector<short> samples(numSamples);
    
    for (int i = 0; i < numSamples; ++i) {
        float t = static_cast<float>(i) / sampleRate;
        float sample = 0.5f * sin(2.0f * M_PI * frequency * t);
        if (frequency2 > 0.0f) {
            sample += 0.3f * sin(2.0f * M_PI * frequency2 * t);
        }
        sample = std::max(-1.0f, std::min(1.0f, sample));
        samples[i] = static_cast<short>(sample * 32767.0f);
    }
    
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, AL_FORMAT_MONO16, samples.data(), 
                 numSamples * sizeof(short), sampleRate);
    
    return buffer;
#else
    (void)frequency;
    (void)duration;
    (void)frequency2;
    return 0;
#endif
}

bool AudioManager::loadSound(const std::string& name, const std::string& filepath) {
#ifdef OPENAL_AVAILABLE
    // Tenta carregar arquivo WAV
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false; // Arquivo não encontrado, não é erro
    }
    
    // Lê o cabeçalho WAV
    char header[44];
    file.read(header, 44);
    
    if (file.gcount() < 44) {
        file.close();
        return false;
    }
    
    // Verifica se é um arquivo WAV válido
    if (strncmp(header, "RIFF", 4) != 0 || strncmp(header + 8, "WAVE", 4) != 0) {
        std::cerr << "Erro: Arquivo não é um WAV válido: " << filepath << std::endl;
        file.close();
        return false;
    }
    
    // Extrai informações do cabeçalho
    int sampleRate = *reinterpret_cast<int*>(&header[24]);
    int numChannels = *reinterpret_cast<short*>(&header[22]);
    int bitsPerSample = *reinterpret_cast<short*>(&header[34]);
    int dataSize = *reinterpret_cast<int*>(&header[40]);
    
    // Lê os dados de áudio
    std::vector<char> audioData(dataSize);
    file.read(audioData.data(), dataSize);
    file.close();
    
    if (file.gcount() < dataSize) {
        std::cerr << "Erro: Não foi possível ler todos os dados do arquivo: " << filepath << std::endl;
        return false;
    }
    
    // Determina o formato OpenAL
    ALenum format;
    if (numChannels == 1) {
        format = (bitsPerSample == 8) ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16;
    } else {
        format = (bitsPerSample == 8) ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16;
    }
    
    // Cria buffer OpenAL
    ALuint buffer;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, format, audioData.data(), dataSize, sampleRate);
    
    // Cria source
    ALuint source;
    alGenSources(1, &source);
    alSourcei(source, AL_BUFFER, buffer);
    
    // Armazena o som
    sounds[name] = {source, buffer, false, 1.0f, false};
    
    std::cout << "Som carregado: " << name << " de " << filepath << std::endl;
    return true;
#else
    (void)name;
    (void)filepath;
    return false;
#endif
}

void AudioManager::unloadSound(const std::string& name) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        stopSound(name);
        alDeleteSources(1, &it->second.source);
        alDeleteBuffers(1, &it->second.buffer);
        sounds.erase(it);
    }
#endif
}

void AudioManager::playSound(const std::string& name, float volume, bool loop) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it == sounds.end()) {
        std::cerr << "Som não encontrado: " << name << std::endl;
        return;
    }
    
    SoundSource& sound = it->second;
    alSourcei(sound.source, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
    alSourcef(sound.source, AL_GAIN, volume * masterVolume);
    
    ALint state;
    alGetSourcei(sound.source, AL_SOURCE_STATE, &state);
    if (state != AL_PLAYING) {
        alSourcePlay(sound.source);
        sound.isPlaying = true;
    }
#endif
}

void AudioManager::stopSound(const std::string& name) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        alSourceStop(it->second.source);
        it->second.isPlaying = false;
    }
#endif
}

void AudioManager::stopAllSounds() {
#ifdef OPENAL_AVAILABLE
    for (auto& pair : sounds) {
        alSourceStop(pair.second.source);
        pair.second.isPlaying = false;
    }
#endif
}

void AudioManager::pauseSound(const std::string& name) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        alSourcePause(it->second.source);
        it->second.isPlaying = false;
    }
#endif
}

void AudioManager::resumeSound(const std::string& name) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        alSourcePlay(it->second.source);
        it->second.isPlaying = true;
    }
#endif
}

void AudioManager::setVolume(const std::string& name, float volume) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        it->second.volume = volume;
        alSourcef(it->second.source, AL_GAIN, volume * masterVolume);
    }
#endif
}

void AudioManager::setMasterVolume(float volume) {
    masterVolume = std::max(0.0f, std::min(1.0f, volume));
#ifdef OPENAL_AVAILABLE
    for (auto& pair : sounds) {
        alSourcef(pair.second.source, AL_GAIN, pair.second.volume * masterVolume);
    }
#endif
}

void AudioManager::playEngineSound(float speed, float maxSpeed) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(engineSoundName);
    if (it == sounds.end()) {
        return;
    }
    
    SoundSource& engine = it->second;
    
    // Só toca o motor se houver velocidade (mais que um pequeno threshold)
    float absSpeed = std::abs(speed);
    const float minSpeedThreshold = 0.5f; // Velocidade mínima para o motor tocar
    
    if (absSpeed < minSpeedThreshold) {
        // Para o motor se o carro estiver parado
        ALint state;
        alGetSourcei(engine.source, AL_SOURCE_STATE, &state);
        if (state == AL_PLAYING) {
            alSourceStop(engine.source);
            engine.isPlaying = false;
        }
        return;
    }
    
    // Calcula pitch baseado na velocidade (0.8 a 1.5)
    float speedRatio = std::min(1.0f, absSpeed / maxSpeed);
    float targetPitch = 0.8f + speedRatio * 0.7f;
    
    // Suaviza a transição do pitch
    currentEnginePitch = currentEnginePitch * 0.9f + targetPitch * 0.1f;
    alSourcef(engine.source, AL_PITCH, currentEnginePitch);
    
    // Ajusta volume baseado na velocidade
    float targetVolume = 0.2f + speedRatio * 0.3f;
    alSourcef(engine.source, AL_GAIN, targetVolume * masterVolume);
    
    // Inicia o som se não estiver tocando
    ALint state;
    alGetSourcei(engine.source, AL_SOURCE_STATE, &state);
    if (state != AL_PLAYING) {
        alSourcePlay(engine.source);
        engine.isPlaying = true;
    }
#endif
}

void AudioManager::playCollisionSound(float intensity) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find("collision");
    if (it == sounds.end()) {
        return;
    }
    
    SoundSource& collision = it->second;
    alSourcef(collision.source, AL_GAIN, 0.5f * intensity * masterVolume);
    alSourcef(collision.source, AL_PITCH, 0.8f + intensity * 0.4f);
    
    // Para o som anterior se estiver tocando e reinicia
    alSourceStop(collision.source);
    alSourcePlay(collision.source);
    collision.isPlaying = true;
#else
    (void)intensity; // Evita warning de parâmetro não usado
#endif
}

void AudioManager::playBackgroundMusic() {
    playSound(backgroundMusicName, 0.2f, true);
}

void AudioManager::stopBackgroundMusic() {
    stopSound(backgroundMusicName);
}

void AudioManager::playGearShiftSound() {
    playSound("gearshift", 0.4f, false);
}

void AudioManager::playFinishLineSound() {
    playSound("finish", 0.6f, false);
}

void AudioManager::playBrakeSound() {
    playSound("brake", 0.5f, false);
}

void AudioManager::playMenuNavigateSound() {
    playSound("menu_navigate", 0.3f, false);
}

void AudioManager::playMenuSelectSound() {
    playSound("menu_select", 0.4f, false);
}

void AudioManager::playIgnitionSound() {
    playSound("ignition", 0.6f, false);
}

bool AudioManager::isSoundPlaying(const std::string& name) const {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it == sounds.end()) {
        return false;
    }
    ALint state;
    alGetSourcei(it->second.source, AL_SOURCE_STATE, &state);
    return state == AL_PLAYING;
#else
    (void)name;
    return false;
#endif
}

void AudioManager::stopSoundAndRewind(const std::string& name) {
#ifdef OPENAL_AVAILABLE
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        alSourceStop(it->second.source);
        alSourceRewind(it->second.source);
        it->second.isPlaying = false;
    }
#else
    (void)name;
#endif
}

void AudioManager::update(float deltaTime) {
    // Atualiza sons contínuos (como motor)
    // Esta função pode ser chamada no game loop para atualizar sons baseados em estado
    (void)deltaTime; // Evita warning de parâmetro não usado
}
