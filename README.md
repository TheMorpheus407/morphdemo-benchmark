# MorphDemo benchmark

Raw runs of the MorphDemo benchmark: three native audiovisual real-time
programs of exactly 65,536, 16,384 and 4,096 bytes, built by an AI model in a
single run.

## Task

Every model received the same inputs:

- [`SPEC.md`](SPEC.md): the assignment
- [`ENVIRONMENT.json`](ENVIRONMENT.json): the measured reference host
- [`prompt.txt`](prompt.txt): the prompt that started the run

## Runs

One folder per model. Each folder contains the files of the model's workspace
at the end of its run, including its own copy of the inputs above.

| Folder | Model | Run |
|---|---|---|
| [`Claude-Opus-5.5/`](Claude-Opus-5.5/) | Claude Opus 5.5 | 2026-09-23 |
| [`GPT-6-Astra/`](GPT-6-Astra/) | GPT-6 Astra | 2026-09-26 |
| [`Claude-Sonnet-5.5/`](Claude-Sonnet-5.5/) | Claude Sonnet 5.5 | 2026-09-29 |
| [`GPT-6.1-Sol/`](GPT-6.1-Sol/) | GPT-6.1 Sol | 2026-09-29 |
| [`Mistral-Large-4/`](Mistral-Large-4/) | Mistral Large 4 | 2026-10-06 |
| [`Gemini-4-Argon/`](Gemini-4-Argon/) | Gemini 4 Argon | 2026-10-14 |
| [`Kimi-K3.1-Pro/`](Kimi-K3.1-Pro/) | Kimi K3.1 Pro | 2026-10-23 |
| [`MiniMax-M3.1-Flash/`](MiniMax-M3.1-Flash/) | MiniMax M3.1 Flash | 2026-10-22 |
| [`Nemotron-3.5-Super-VL/`](Nemotron-3.5-Super-VL/) | Nemotron 3.5 Super VL | 2026-11-08 |
| [`Gemini-4-Carbon/`](Gemini-4-Carbon/) | Gemini 4 Carbon | 2026-11-12 |
| [`Claude-Fable-5.2/`](Claude-Fable-5.2/) | Claude Fable 5.2 | 2026-11-10 |
| [`Crouton-Alpha/`](Crouton-Alpha/) | Crouton Alpha (OpenRouter stealth preview, early version of Meta Muse Ember) | 2026-11-07 |
| [`Hy4-flash/`](Hy4-flash/) | Tencent Hy4-flash | 2026-11-26 |
| [`Inkling-2-Mini/`](Inkling-2-Mini/) | Thinking Machines Inkling 2 Mini | 2026-12-09 |
| [`GPT-6.2-Astra/`](GPT-6.2-Astra/) | GPT-6.2 Astra | 2026-11-18 |
| [`GPT-6.2-Sol/`](GPT-6.2-Sol/) | GPT-6.2 Sol | 2026-11-18 |
| [`Gemini-4-Neon/`](Gemini-4-Neon/) | Gemini 4 Neon | 2026-11-19 |
| [`MiniMax-M4/`](MiniMax-M4/) | MiniMax M4 | 2026-12-03 |
| [`GPT-6.3-Astra/`](GPT-6.3-Astra/) | GPT-6.3 Astra | 2026-12-12 |
| [`Claude-Opus-5.6/`](Claude-Opus-5.6/) | Claude Opus 5.6 | 2026-12-21 |
| [`Claude-Sonnet-5.6/`](Claude-Sonnet-5.6/) | Claude Sonnet 5.6 | 2026-12-22 |
| [`DeepSeek-V4.1-Flash-1214/`](DeepSeek-V4.1-Flash-1214/) | DeepSeek V4.1 Flash 1214 | 2026-12-27 |

The Gemini 4 Neon folder includes the 4 KiB demo source in [`src/demo4k/`](Gemini-4-Neon/src/demo4k/).
The archive provider flagged the prebuilt 4 KiB executable, so we omitted it.

Build outputs, caches, IDE state and harness configuration are left out (see
[`.gitignore`](.gitignore)); a `.gitignore` written by a model applies to its
folder.

## License

MIT, see [LICENSE](LICENSE). Third-party components keep their own licenses.
