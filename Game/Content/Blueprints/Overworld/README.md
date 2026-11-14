# Overworld Blueprints — index

Blueprints are binary; use this list instead of opening assets to find the
right one. Keep it current when adding, renaming, or removing a Blueprint here.

| Blueprint | Parent (— = not recorded) | Responsibility | Guide |
|---|---|---|---|
| `BP_OverworldCamera` | — | Independent placed StartTown camera | `docs/editor-guides/overworld/starttown-camera.md` |
| `Dialogue/BP_NPCDialogueComponent` | — | Shared NPC dialogue: messages, facing, talk clips | `docs/editor-guides/overworld/npc-dialogue.md` |
| `Dialogue/BP_PlayerConversationComponent` | — | Player-side talk input: C reveal/advance, X skip, held-X repeat | `docs/editor-guides/overworld/npc-dialogue.md` |
| `Dialogue/BP_TextboxDebugComponent` | — | F9 textbox variant debug carousel | `docs/editor-guides/overworld/npc-dialogue.md` |
| `NPCs/BP_Worker_NPC` | `Character` | Office worker NPC, idle (eye-close/yawn), `TextboxAnchor` | `Game/Tools/Characters/OfficeWorker/README.md` |
| `NPCs/BP_WorkerDialogueComponent` | `BP_NPCDialogueComponent` | Worker messages and facing clip slots | same |
| `NPCs/BP_Professor_NPC` | `Character` | Professor NPC, idle cycle (whistle/scroll) | `Game/Tools/Characters/Professor/README.md` |
| `NPCs/BP_ProfessorDialogueComponent` | `BP_NPCDialogueComponent` | Professor's four welcome messages | same |
| `NPCs/BP_ProfessorWhistleNotes` | — | Independently editable music-note child actor | same |
| `Player/BP_MC` | `BP_Trainer` | Hand-pixel MC: sprite preview, facing clips, stride | `Game/Tools/Characters/Player/handpixel/README.md` |
| `Player/BP_MCGameMode` | — | StartTown game mode using `BP_MC` | same |

Related assets outside this folder:

- `/Game/Art/trainer/idle/BP_Trainer` — base player (movement, `PlayerConversation`).
- `/Game/UI/Overworld/Dialogue/WBP_NPCDialogue`, `/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu` — dialogue widgets.
- `Game/Tools/Overworld/blueprints/` — Blueprint graph source text.
