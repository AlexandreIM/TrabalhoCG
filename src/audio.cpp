// Áudio do jogo: música de fundo em loop e efeitos sonoros ao coletar.
// Usa a biblioteca miniaudio (include/miniaudio.h, arquivo único), que
// decodifica MP3 e conversa com o sistema de som de cada plataforma.
//
// A música pode tocar mais devagar sem ficar mais grave: ela passa por um
// "time-stretcher" (algoritmo WSOLA, abaixo), que muda a duração do áudio
// mantendo a altura das notas.

// No Windows, o miniaudio inclui <windows.h>, que define "min" e "max" como
// macros. Elas quebram std::min() e std::max() (erro C2589 no MSVC).
// NOMINMAX pede para <windows.h> não definir essas macros. Nas outras
// plataformas não tem efeito.
#define NOMINMAX
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING   // só tocamos áudio, não gravamos arquivos
#define MA_NO_GENERATION // não usamos geradores de onda/ruído
#include "miniaudio.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#define AUDIO_MAX_SOUNDS 8

static ma_engine g_AudioEngine;
static bool      g_AudioReady = false;

static ma_sound g_Sounds[AUDIO_MAX_SOUNDS];
static bool     g_SoundLoaded[AUDIO_MAX_SOUNDS] = { false };

// ---------------------------------------------------------------------------
// Time-stretch por WSOLA (Waveform Similarity Overlap-Add).
//
// A saída é montada somando "grãos" de STRETCH_WINDOW quadros, multiplicados
// por uma janela de Hann e espaçados de STRETCH_HOP quadros (50% de
// sobreposição, que soma exatamente 1). Na entrada, o início de cada grão
// avança STRETCH_HOP * taxa quadros: com taxa 0.5, cada trecho da música é
// usado duas vezes, e ela dura o dobro. Para não criar batimentos, cada grão
// é deslocado até STRETCH_SEEK quadros em torno da posição nominal, para o
// ponto mais parecido com a continuação natural do grão anterior (máxima
// correlação). Com taxa 1, a música passa intacta.
// ---------------------------------------------------------------------------

#define STRETCH_CHANNELS    2
#define STRETCH_WINDOW      2048 // Tamanho do grão, em quadros (~46 ms a 44.1 kHz)
#define STRETCH_HOP         (STRETCH_WINDOW/2)
#define STRETCH_SEEK        384  // Deslocamento máximo do grão na busca, em quadros
#define STRETCH_CORR_LENGTH 1024 // Quadros comparados na busca
#define STRETCH_CORR_STEP   4    // Passo, em quadros, dentro da comparação (custo menor)
#define STRETCH_INPUT_CAP   16384 // Capacidade do buffer de entrada, em quadros

struct TimeStretcher
{
    ma_data_source_base base;    // deve ser o primeiro campo (exigência da miniaudio)
    ma_decoder          decoder; // lê o MP3 da música, em loop

    std::atomic<float> rate;     // velocidade de reprodução, escrita pela thread do jogo

    // Entrada decodificada: quadros [input_start, input_start + input_frames)
    float     input[STRETCH_INPUT_CAP * STRETCH_CHANNELS];
    long long input_start;
    long long input_frames;

    double    nominal_position; // onde o próximo grão começaria sem a busca
    long long natural_next;     // continuação natural do grão anterior
    bool      first_grain;

    float accumulator[STRETCH_WINDOW * STRETCH_CHANNELS]; // soma dos grãos sobrepostos
    float window[STRETCH_WINDOW];

    float ready[STRETCH_HOP * STRETCH_CHANNELS]; // saída pronta, ainda não entregue
    int   ready_offset;
};

static TimeStretcher g_Music;
static ma_sound      g_MusicSound;
static bool          g_MusicLoaded = false;

// Quadro "frame", canal "channel", da entrada (absoluto, desde o começo)
static inline float StretchInput(const TimeStretcher* s, long long frame, int channel)
{
    return s->input[(frame - s->input_start) * STRETCH_CHANNELS + channel];
}

// Descarta a entrada antes do quadro "frame", que não será mais usada
static void StretchDiscard(TimeStretcher* s, long long frame)
{
    long long drop = frame - s->input_start;
    if (drop <= 0)
        return;
    if (drop > s->input_frames)
        drop = s->input_frames;

    memmove(s->input, s->input + drop * STRETCH_CHANNELS,
            (size_t)((s->input_frames - drop) * STRETCH_CHANNELS) * sizeof(float));
    s->input_start  += drop;
    s->input_frames -= drop;
}

// Decodifica a entrada até (pelo menos) o quadro "end", exclusive
static void StretchEnsure(TimeStretcher* s, long long end)
{
    while (s->input_start + s->input_frames < end && s->input_frames < STRETCH_INPUT_CAP)
    {
        ma_uint64 wanted = (ma_uint64)(STRETCH_INPUT_CAP - s->input_frames);
        ma_uint64 got = 0;
        ma_data_source_read_pcm_frames(&s->decoder, s->input + s->input_frames * STRETCH_CHANNELS, wanted, &got);

        if (got == 0) // erro de leitura: completa com silêncio para não travar
        {
            memset(s->input + s->input_frames * STRETCH_CHANNELS, 0, (size_t)(wanted * STRETCH_CHANNELS) * sizeof(float));
            got = wanted;
        }
        s->input_frames += (long long)got;
    }
}

// Similaridade entre o trecho que começa em "candidate" e o que começa em
// "reference": correlação normalizada pela energia do candidato.
static float StretchSimilarity(const TimeStretcher* s, long long candidate, long long reference)
{
    float correlation = 0.0f, energy = 1e-9f;
    for (int i = 0; i < STRETCH_CORR_LENGTH; i += STRETCH_CORR_STEP)
    {
        float a = StretchInput(s, candidate + i, 0) + StretchInput(s, candidate + i, 1);
        float b = StretchInput(s, reference + i, 0) + StretchInput(s, reference + i, 1);
        correlation += a * b;
        energy      += a * a;
    }
    return correlation / sqrtf(energy);
}

// Produz mais STRETCH_HOP quadros de saída, somando um novo grão
static void StretchProcessGrain(TimeStretcher* s)
{
    float rate = s->rate.load(std::memory_order_relaxed);
    long long nominal = (long long)floor(s->nominal_position + 0.5);
    long long chosen;

    if (s->first_grain)
    {
        StretchEnsure(s, nominal + STRETCH_WINDOW);
        chosen = nominal;
        s->first_grain = false;
    }
    else if (fabsf(rate - 1.0f) < 0.001f)
    {
        // Velocidade normal: a continuação natural reconstrói o áudio original
        StretchEnsure(s, s->natural_next + STRETCH_WINDOW);
        chosen = s->natural_next;
    }
    else
    {
        long long low = nominal - STRETCH_SEEK;
        if (low < s->input_start)
            low = s->input_start;
        long long high = nominal + STRETCH_SEEK;
        StretchEnsure(s, std::max(high, s->natural_next) + STRETCH_WINDOW);

        chosen = nominal;
        float best = -1e30f;
        for (long long candidate = low; candidate <= high; candidate += 2)
        {
            float similarity = StretchSimilarity(s, candidate, s->natural_next);
            if (similarity > best)
            {
                best   = similarity;
                chosen = candidate;
            }
        }
    }

    // Soma o grão escolhido, com janela de Hann, ao acumulador
    for (int i = 0; i < STRETCH_WINDOW; ++i)
        for (int c = 0; c < STRETCH_CHANNELS; ++c)
            s->accumulator[i * STRETCH_CHANNELS + c] += s->window[i] * StretchInput(s, chosen + i, c);

    // A primeira metade do acumulador está completa: vira saída
    memcpy(s->ready, s->accumulator, sizeof(s->ready));
    memmove(s->accumulator, s->accumulator + STRETCH_HOP * STRETCH_CHANNELS, sizeof(s->ready));
    memset(s->accumulator + STRETCH_HOP * STRETCH_CHANNELS, 0, sizeof(s->ready));
    s->ready_offset = 0;

    s->natural_next = chosen + STRETCH_HOP;
    if (fabsf(rate - 1.0f) < 0.001f)
        s->nominal_position = (double)s->natural_next; // mantém as posições sincronizadas
    else
        s->nominal_position += rate * STRETCH_HOP;

    StretchDiscard(s, std::min((long long)floor(s->nominal_position + 0.5) - STRETCH_SEEK, s->natural_next));
}

static ma_result StretchOnRead(ma_data_source* data_source, void* frames_out, ma_uint64 frame_count, ma_uint64* frames_read)
{
    TimeStretcher* s = (TimeStretcher*)data_source;
    float* out = (float*)frames_out;
    ma_uint64 written = 0;

    while (written < frame_count)
    {
        if (s->ready_offset >= STRETCH_HOP)
            StretchProcessGrain(s);

        ma_uint64 available = (ma_uint64)(STRETCH_HOP - s->ready_offset);
        ma_uint64 n = std::min(available, frame_count - written);
        memcpy(out + written * STRETCH_CHANNELS, s->ready + s->ready_offset * STRETCH_CHANNELS,
               (size_t)(n * STRETCH_CHANNELS) * sizeof(float));
        s->ready_offset += (int)n;
        written += n;
    }

    if (frames_read != NULL)
        *frames_read = written;
    return MA_SUCCESS;
}

static ma_result StretchOnSeek(ma_data_source*, ma_uint64)
{
    return MA_NOT_IMPLEMENTED;
}

static ma_result StretchOnGetDataFormat(ma_data_source* data_source, ma_format* format, ma_uint32* channels, ma_uint32* sample_rate, ma_channel* channel_map, size_t channel_map_cap)
{
    TimeStretcher* s = (TimeStretcher*)data_source;
    *format      = ma_format_f32;
    *channels    = STRETCH_CHANNELS;
    *sample_rate = s->decoder.outputSampleRate;
    ma_channel_map_init_standard(ma_standard_channel_map_default, channel_map, channel_map_cap, STRETCH_CHANNELS);
    return MA_SUCCESS;
}

static ma_data_source_vtable g_StretchVTable = {
    StretchOnRead,
    StretchOnSeek,
    StretchOnGetDataFormat,
    NULL, // cursor: desconhecido (a música é infinita, em loop)
    NULL, // duração: desconhecida
    NULL, // looping: feito pelo decodificador
    0
};

static bool StretchInit(TimeStretcher* s, const char* filename)
{
    ma_decoder_config decoder_config = ma_decoder_config_init(ma_format_f32, STRETCH_CHANNELS, 0);
    if (ma_decoder_init_file(filename, &decoder_config, &s->decoder) != MA_SUCCESS)
        return false;
    ma_data_source_set_looping(&s->decoder, MA_TRUE);

    ma_data_source_config config = ma_data_source_config_init();
    config.vtable = &g_StretchVTable;
    if (ma_data_source_init(&config, &s->base) != MA_SUCCESS)
    {
        ma_decoder_uninit(&s->decoder);
        return false;
    }

    s->rate.store(1.0f);
    s->input_start = s->input_frames = 0;
    s->nominal_position = 0.0;
    s->natural_next = 0;
    s->first_grain = true;
    s->ready_offset = STRETCH_HOP; // nada pronto ainda
    memset(s->accumulator, 0, sizeof(s->accumulator));
    for (int i = 0; i < STRETCH_WINDOW; ++i)
        s->window[i] = 0.5f - 0.5f * cosf(2.0f * 3.14159265f * i / STRETCH_WINDOW);
    return true;
}

// ---------------------------------------------------------------------------

// Inicializa o dispositivo de áudio. Se falhar (ex.: máquina sem placa de
// som), o jogo continua funcionando, só que em silêncio.
bool Audio_Init()
{
    if (ma_engine_init(NULL, &g_AudioEngine) != MA_SUCCESS)
    {
        fprintf(stderr, "Aviso: nao foi possivel inicializar o audio.\n");
        return false;
    }
    g_AudioReady = true;
    return true;
}

// Carrega um efeito sonoro no slot "id". O arquivo é decodificado inteiro
// para a memória, então tocá-lo depois não acessa o disco.
bool Audio_LoadSound(int id, const char* filename)
{
    if (!g_AudioReady || id < 0 || id >= AUDIO_MAX_SOUNDS)
        return false;

    if (ma_sound_init_from_file(&g_AudioEngine, filename, MA_SOUND_FLAG_DECODE, NULL, NULL, &g_Sounds[id]) != MA_SUCCESS)
    {
        fprintf(stderr, "Aviso: nao foi possivel carregar o som \"%s\".\n", filename);
        return false;
    }
    g_SoundLoaded[id] = true;
    return true;
}

// Toca o efeito do slot "id" desde o começo. Se ele já estava tocando,
// recomeça (evita empilhar várias cópias do mesmo som).
void Audio_PlaySound(int id)
{
    if (id < 0 || id >= AUDIO_MAX_SOUNDS || !g_SoundLoaded[id])
        return;

    ma_sound_seek_to_pcm_frame(&g_Sounds[id], 0);
    ma_sound_start(&g_Sounds[id]);
}

// Toca a música de fundo em loop, passando pelo time-stretcher. Ela é lida
// do disco aos poucos, pois decodificada inteira ocuparia dezenas de MB.
bool Audio_PlayMusic(const char* filename, float volume)
{
    if (!g_AudioReady)
        return false;

    if (!StretchInit(&g_Music, filename))
    {
        fprintf(stderr, "Aviso: nao foi possivel carregar a musica \"%s\".\n", filename);
        return false;
    }

    if (ma_sound_init_from_data_source(&g_AudioEngine, &g_Music, 0, NULL, &g_MusicSound) != MA_SUCCESS)
    {
        ma_data_source_uninit(&g_Music);
        ma_decoder_uninit(&g_Music.decoder);
        fprintf(stderr, "Aviso: nao foi possivel tocar a musica.\n");
        return false;
    }
    g_MusicLoaded = true;

    ma_sound_set_volume(&g_MusicSound, volume);
    ma_sound_start(&g_MusicSound);
    return true;
}

// Muda a velocidade de reprodução da música (1 = original), sem mudar a
// altura das notas.
void Audio_SetMusicSpeed(float speed)
{
    if (g_MusicLoaded)
        g_Music.rate.store(speed, std::memory_order_relaxed);
}

// Libera os sons e fecha o dispositivo de áudio.
void Audio_Shutdown()
{
    if (!g_AudioReady)
        return;

    for (int id = 0; id < AUDIO_MAX_SOUNDS; ++id)
        if (g_SoundLoaded[id])
            ma_sound_uninit(&g_Sounds[id]);

    if (g_MusicLoaded)
    {
        ma_sound_uninit(&g_MusicSound);
        ma_data_source_uninit(&g_Music);
        ma_decoder_uninit(&g_Music.decoder);
    }

    ma_engine_uninit(&g_AudioEngine);
    g_AudioReady = false;
}
