# Content/Characters

This folder is intentionally empty in the scaffold. Character assets are
binary editor assets (skeletal meshes, animation blueprints, materials)
that cannot be authored outside the Unreal Editor.

## Assets created here (in the editor)

- Footballer skeletal meshes (one rig shared by all outfield players,
  plus a distinct goalkeeper variant if needed)
- Animation Blueprints driving locomotion, passing, shooting and tackling
  for `AFootballerCharacter`
- Kit materials — one material instance per team, using the
  PrimaryKitColor / SecondaryKitColor values from `Content/Data/teams.csv`
- Any imported animation sequences (run, sprint, kick, save, celebrate)
