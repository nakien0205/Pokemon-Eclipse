# Step 9 — Asset Creation

## Purpose

Create the reusable source-asset kit needed to assemble the starting area of
Hau'oli Outskirts. This step creates source assets only. It does not create or
edit an Unreal map, import assets into Unreal, alter gameplay, or make Git
changes.

The existing source kit contains grass, ground, a house, and trees. The next
asset task is the **Fence** family.

## Standalone Session Rule

This guide is the complete project context for an individual Step 9 asset task.
The new session reads this guide, launches its required research subagent, and
then works only on its named asset task.

Do not require the session to read `AGENTS.md`, `production/session-state/active.md`,
`index.md`, GDDs, historical session logs, prior research reports, or unrelated
source assets. Read another project document only when the user explicitly
names it or the task cannot proceed without a concrete fact that this guide and
the new research report do not provide.

## Non-Negotiable Research Rule

Every new asset task starts by spawning a subagent within the session to research about the asset. 
Before you inspects references, designs an asset, opens Blender, writes a source file, or
edits a project file, you must launch a research subagent with these settings:

| Setting | Required value |
| --- | --- |
| Model | ChatGPT Web |
| Reasoning | High |
| Scope | One named asset task only |
| Access | Research and report only; no repository writes |

For example, the task is to design `Fence` so you must spawn a subagent for researching within the session then reads the returned report.
Before you perform the asset creation, you must report back to the user what you are going to do, a user preference is expected.

The research prompt must ask for:

1. Evidence of how the named asset family appears in Pokémon Ultra Sun and
   Ultra Moon's Hau'oli Outskirts and the connected early Route 1 area.
2. A distinction between confirmed game features and reusable interpretations.
3. Source links and concise notes on form, placement role, and useful variants.
4. A bounded recommendation for the single task, without creating map layout,
   unrelated props, or later asset families.

The research report informs the task. It does not authorize visual choices by
itself: the owner remains responsible for visual direction and acceptance.

You can you computer-use for checking the Blender asset if needed. The subagent
can use the internet for searching, no limitation.

## Source Location and Naming

Every authored source asset, export, baked texture, and rebuild recipe belongs
under this root:

`D:\Python\Projects\Pokemon Solarus\Game\SourceAssets\Environment`

Use a family folder and an asset folder below that root when useful. For
example:

```text
Game/SourceAssets/Environment/
  Fences/
    Fence_WoodStraight/
      Fence_WoodStraight.blend
      Fence_WoodStraight.fbx
      Fence_WoodStraight_BaseColor.png
```

All filenames must follow this form:

```text
{asset name}_{meaningful suffix}
```

Examples: `House_Compact`, `House_Proportion`, `Fence_WoodStraight`, and
`Rock_CliffCorner`. Extensions follow the full name. The suffix identifies a
real variant, role, or file purpose; do not use vague suffixes such as
`Final`, `New`, or `Test`.

## Asset-Family Order

Create one family at a time. Do not begin the next family until the current
family has been saved, reopened, checked, and handed off.

| Order | Family | Purpose |
| --- | --- | --- |
| 1 | Fence | Define paths, boundaries, and safe traversal edges. |
| 2 | Bush and flower | Fill vegetation layers between grass and trees. |
| 3 | Rock and cliff | Form small obstacles, ledges, and terrain boundaries. |
| 4 | Path | Establish the readable walking surface through the area. |
| 5 | Beach, shoreline, and water boundary | Support the coastal edge of the starting area. |
| 6 | Small prop | Add signs, posts, lamps, retaining pieces, and other place-making objects supported by research. |
| 7 | Building variants | Create only the building categories needed once the environment kit is usable. |

Grass, ground, house, and tree work are already separate source-asset families.
Do not recreate them during this step unless a later, explicitly scoped task
identifies a concrete defect.

## Per-Task Workflow

1. Launch the ChatGPT Web / High research subagent within this session before any task work.
2. Read the research report and state the exact asset names to be created.
3. Create the asset directly in Blender, preserving independently editable
   objects, transforms, materials, and textures where the asset requires them.
4. Save the editable Blender source, any required export, packed/baked
   textures, and any rebuild recipe inside the Environment source tree.
5. Reopen the Blender file and verify that the source is present and usable.
6. Report the saved paths, the verified variants, and anything deferred.

Do not create a map, place actors, import into Unreal, run PIE, change
presentation owned by the user, or expand into another asset family unless the
user gives a separate task. You can start spawining the subagent right away after reading this.

## Completion Standard for One Asset Task

An asset task is ready for owner review when:

- the research subagent completed first in that new session;
- every deliverable is inside `Game/SourceAssets/Environment`;
- filenames use `{asset name}_{meaningful suffix}`;
- the editable Blender file reopens successfully;
- independently authorable parts remain independently selectable and editable;
- the handoff identifies what was created and what was not created.

Unreal import, level placement, and PIE acceptance are separate later tasks.
