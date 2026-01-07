#ifndef AUDIO_HPP
#define AUDIO_HPP

#include <string>
#include <map>
#include <vector>

// Verifica se OpenAL está disponível
#ifdef __has_include
    #if __has_include(<AL/al.h>)
        #include <AL/al.h>
        #include <AL/alc.h>
        #define OPENAL_AVAILABLE
    #endif
#else
    // Fallback: tenta incluir diretamente
    #ifdef _WIN32
        #include <al.h>
        #include <alc.h>
        #define OPENAL_AVAILABLE
    #else
        // Linux: tenta incluir
        #include <AL/al.h>
        #include <AL/alc.h>
        #define OPENAL_AVAILABLE
    #endif
#endif

// Se OpenAL não estiver disponível, define tipos stub
#ifndef OPENAL_AVAILABLE
    typedef unsigned int ALuint;
    typedef void* ALCdevice;
    typedef void* ALCcontext;
    #define AL_FORMAT_MONO16 0
    #define AL_LOOPING 0
    #define AL_GAIN 0
    #define AL_PITCH 0
    #define AL_SOURCE_STATE 0
    #define AL_PLAYING 0
    #define AL_INVERSE_DISTANCE_CLAMPED 0
    #define AL_TRUE 1
    #define AL_FALSE 0
    inline void alGenBuffers(int, ALuint*) {}
    inline void alGenSources(int, ALuint*) {}
    inline void alBufferData(ALuint, int, void*, int, int) {}
    inline void alSourcei(ALuint, int, int) {}
    inline void alSourcef(ALuint, int, float) {}
    inline void alSourcePlay(ALuint) {}
    inline void alSourceStop(ALuint) {}
    inline void alSourceRewind(ALuint) {}
    inline void alSourcePause(ALuint) {}
    inline void alGetSourcei(ALuint, int, int*) {}
    inline void alDeleteSources(int, ALuint*) {}
    inline void alDeleteBuffers(int, ALuint*) {}
    inline void alDistanceModel(int) {}
    inline ALCdevice* alcOpenDevice(const char*) { return nullptr; }
    inline ALCcontext* alcCreateContext(ALCdevice*, const int*) { return nullptr; }
    inline int alcMakeContextCurrent(ALCcontext*) { return 0; }
    inline void alcDestroyContext(ALCcontext*) {}
    inline int alcCloseDevice(ALCdevice*) { return 0; }
#endif

// Estrutura para armazenar informações de um som
struct SoundSource {
    ALuint source;
    ALuint buffer;
    bool isPlaying;
    float volume;
    bool loop;
};

// Classe para gerenciar o sistema de áudio
class AudioManager {
public:
    AudioManager();
    ~AudioManager();
    
    // Inicialização e limpeza
    bool init();
    void cleanup();
    
    // Carregar e descarregar sons
    bool loadSound(const std::string& name, const std::string& filepath);
    void unloadSound(const std::string& name);
    
    // Reproduzir sons
    void playSound(const std::string& name, float volume = 1.0f, bool loop = false);
    void stopSound(const std::string& name);
    void stopAllSounds();
    void pauseSound(const std::string& name);
    void resumeSound(const std::string& name);
    
    // Controle de volume
    void setVolume(const std::string& name, float volume);
    void setMasterVolume(float volume);
    
    // Sons específicos do jogo
    void playEngineSound(float speed, float maxSpeed); // Som do motor baseado na velocidade
    void playCollisionSound(float intensity = 1.0f); // Som de colisão
    void playBackgroundMusic(); // Música de fundo
    void stopBackgroundMusic();
    void playGearShiftSound(); // Som de mudança de marcha
    void playFinishLineSound(); // Som ao cruzar linha de meta
    void playBrakeSound(); // Som de travagem/freio
    void playMenuNavigateSound(); // Som ao navegar no menu
    void playMenuSelectSound(); // Som ao selecionar no menu
    void playIgnitionSound(); // Som de ignição do carro
    bool isSoundPlaying(const std::string& name) const;
    void stopSoundAndRewind(const std::string& name);
    
    // Atualização (para sons contínuos como motor)
    void update(float deltaTime);
    
    // Verificar se está inicializado
    bool isInitialized() const { return initialized; }

private:
    // Funções auxiliares para criar buffers de som sintetizados
    ALuint createEngineSoundBuffer();
    ALuint createCollisionSoundBuffer();
    ALuint createGearShiftSoundBuffer();
    ALuint createFinishSoundBuffer();
    ALuint createBackgroundMusicBuffer();
    ALuint createBrakeSoundBuffer();
    ALuint createMenuNavigateSoundBuffer();
    ALuint createMenuSelectSoundBuffer();
    void createBasicSounds();
    ALCdevice* device;
    ALCcontext* context;
    bool initialized;
    float masterVolume;
    
    // Mapa de sons carregados
    std::map<std::string, SoundSource> sounds;
    
    // Sons específicos
    std::string engineSoundName;
    std::string backgroundMusicName;
    float currentEnginePitch;
    
    // Função auxiliar para criar buffer de som simples (para testes)
    ALuint createSimpleSoundBuffer(float frequency, float duration, float frequency2 = 0.0f);
};

#endif // AUDIO_HPP
