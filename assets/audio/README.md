# Arquivos de Áudio Personalizados

Esta pasta contém os arquivos de áudio do jogo. Você pode substituir os sons sintetizados por seus próprios arquivos.

## Formatos Suportados

- **WAV** (recomendado) - Formato não comprimido, melhor qualidade
- O arquivo deve ser WAV padrão (PCM, 8 ou 16 bits, mono ou estéreo)

## Arquivos Necessários

Coloque os seguintes arquivos nesta pasta para substituir os sons sintetizados:

1. **engine.wav** - Som do motor do carro (deve ser um loop curto, ~0.5-1 segundo)
2. **collision.wav** - Som de colisão (som curto, ~0.3-0.5 segundos)
3. **gearshift.wav** - Som de mudança de marcha (som muito curto, ~0.1-0.2 segundos)
4. **finish.wav** - Som ao cruzar linha de meta (som curto, ~1-2 segundos)
5. **background.wav** - Música de fundo (pode ser longo, será reproduzido em loop)

## Como Adicionar Seus Próprios Sons

1. **Prepare seus arquivos de áudio:**
   - Converta para WAV se necessário (use Audacity, FFmpeg, ou outro editor)
   - Para o motor: use um loop curto e suave
   - Para colisões: use um som de impacto curto
   - Para música de fundo: pode ser mais longo, será repetido

2. **Coloque os arquivos nesta pasta:**
   ```
   assets/audio/engine.wav
   assets/audio/collision.wav
   assets/audio/gearshift.wav
   assets/audio/finish.wav
   assets/audio/background.wav
   ```

3. **Recompile o jogo:**
   ```bash
   make clean && make
   ```

4. **Execute o jogo:**
   - Se os arquivos forem encontrados, serão usados automaticamente
   - Se não forem encontrados, o jogo usará sons sintetizados melhorados

## Dicas

- **Motor (engine.wav)**: Use um som de motor real de carro, ou um loop de ruído filtrado. Deve ser curto (0.5-1s) para loop suave.
- **Colisão (collision.wav)**: Use um som de impacto, batida ou crash. Deve ser curto e impactante.
- **Mudança de marcha (gearshift.wav)**: Use um som de "click" ou "clunk" curto.
- **Linha de meta (finish.wav)**: Use uma fanfarra, apito ou som de celebração.
- **Música de fundo (background.wav)**: Use uma música instrumental suave que funcione bem em loop.

## Conversão de Formatos

Se você tem arquivos em outros formatos (MP3, OGG, etc.), converta para WAV:

**Usando FFmpeg:**
```bash
ffmpeg -i seu_arquivo.mp3 -ar 44100 -ac 2 assets/audio/engine.wav
```

**Usando Audacity:**
1. Abra o arquivo
2. Exportar > Exportar como WAV
3. Escolha: WAV (Microsoft) signed 16-bit PCM
4. Sample Rate: 44100 Hz

## Nota

Se você não adicionar arquivos aqui, o jogo usará sons sintetizados melhorados e mais harmoniosos.

