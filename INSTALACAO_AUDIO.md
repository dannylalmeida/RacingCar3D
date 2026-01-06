# Instalação do Sistema de Áudio

O sistema de áudio requer a biblioteca OpenAL. Para instalar no Linux:

## Ubuntu/Debian:
```bash
sudo apt-get update
sudo apt-get install libopenal-dev openal-soft
```

## Fedora:
```bash
sudo dnf install openal-soft-devel
```

## Arch Linux:
```bash
sudo pacman -S openal
```

## Verificação:
Após a instalação, verifique se os headers estão disponíveis:
```bash
ls /usr/include/AL/al.h
ls /usr/include/AL/alc.h
```

Se os arquivos existirem, o sistema de áudio deve compilar e funcionar corretamente.

## Funcionalidades Implementadas:
- ✅ Som do motor (varia com a velocidade)
- ✅ Som de colisão (varia com a intensidade)
- ✅ Som de mudança de marcha
- ✅ Som ao cruzar linha de meta
- ✅ Música de fundo (loop contínuo)
- ✅ Controle de volume
- ✅ Pausa/Resume de sons

