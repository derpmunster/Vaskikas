# The factory presets, group by group (read by make_presets.py).

# ==== Solo brass ================================================================================================================
add("Solo Brass", "Orchestral", "Acoustic", solo("trumpet", **HALL, windStage=.4), [
("Concert Trumpet", {}, "A trumpet on its chair in the orchestra. Play it with velocity: soft is round, hard is bright."),
("Lyrical Trumpet", dict(windVibrato=.7, windBright=.42, windSlur=.42, windDynamics=0.8, windVibDelay=.45), "Long singing lines, with vibrato that comes late."),
("Fanfare Trumpet", dict(windBright=.64, windDynamics=.75, windVibrato=.2, windEnds=.15), "Clear, hard starts for signals and fanfares."),
("Offstage Trumpet", dict(windStage=.95, windBright=.36, **room(.38, .9, 3.6)), "Far behind the orchestra."),
("Straight Mute Trumpet", dict(windMute=MUTE["straight"]), "Thin and biting, for short figures over an orchestra."),
])
add("Solo Brass", "Jazz", "Acoustic", solo("trumpet", **CLUB, windStage=.2), [
("Jazz Trumpet", dict(windFrill=FRILL["feel"], windFrills=.5, windVibrato=.65, windAir=.6), "Scoops, falls and shakes come now and then, where a player would."),
("Harmon Blue", dict(windMute=MUTE["harmon"], windVibrato=.4, windAir=.6, windSlur=.45, **room(.2, .6, 2.2)), "The harmon mute without its stem, close and lonely at night."),
("Cup Mute Trumpet", dict(windMute=MUTE["cup"], windVibrato=.6), "Soft and nasal, as in old dance bands."),
("Bucket Trumpet", dict(windMute=MUTE["bucket"], windVibrato=.55), "The edge taken off, for playing behind a singer."),
("Plunger Talk Trumpet", dict(windMute=MUTE["plunger"], windFrill=FRILL["growl"], windFrills=.3, modEnvA=.09, modEnvD=.35, modEnvS=.15, **mods(("modenv", "mute", 1), ("wheel", "mute", .8))), "Every note opens the plunger and says wah. The mod wheel holds it open."),
("Growling Trumpet", dict(windFrill=FRILL["growl"], windFrills=.6, windBright=.6), "Rough all the way, from the throat."),
])
add("Solo Brass", "Pop", "Acoustic", solo("trumpet", **STUDIO, windStage=.12), [
("Pop Trumpet", dict(windBright=.58, windHuman=.4, windVibrato=.35), "Close to the microphone, to sit in front of a track."),
("Lead Trumpet", dict(windBright=.72, windDynamics=.7, windFrill=FRILL["feel"], windFrills=.3, windVibrato=.7), "The one on top who plays the high notes."),
("Falling Trumpet", dict(windFrill=FRILL["fall"], windFrills=.5, windBright=.6), "Every note falls off at its end. Hold it as long as the note, let go for the fall."),
("Soft Bedroom Trumpet", dict(windBright=.3, windAir=.8, windDynamics=.35, windVibrato=.4, **room(.2, .6, 2.4), **echo(.1)), "Hardly blown, all air, very near."),
])
add("Solo Brass", "Jazz", "Acoustic", solo("flugel", **CLUB, windStage=.2), [
("Flugelhorn Ballad", dict(windDynamics=0.8, windVibrato=.85, windVibDelay=.25, windHuman=.8, windFrill=FRILL["feel"], windFrills=.3, windChamber=.3, windSlur=.45, windAir=0.5, **room(.2, .6, 2.2)), "Warm and slow. The sound of a last dance."),
("Warm Flugelhorn", dict(windBright=.42), "Round in the middle register, close."),
("Bright Flugelhorn", dict(windBright=.66, windDynamics=.7), "Pushed until it nearly is a trumpet."),
("Flugelhorn Scoops", dict(windFrill=FRILL["scoop"], windFrills=.45, windVibrato=.6), "Slides up into every tongued note."),
("Flugelhorn at the Window", dict(windAir=.75, windBright=.35, windStage=.6, **room(.32, .8, 3.4), **echo(.12, 5)), "Far, soft and full of air."),
])
add("Solo Brass", "Orchestral", "Acoustic", solo("horn", **HALL, windStage=.5), [
("Concert Horn", {}, "The French horn of the orchestra, blown away from you into the hall."),
("Hunting Horn", dict(windBright=.66, windDynamics=.75, windVibrato=0), "Open calls in fourths and fifths. Hard keys rasp."),
("Dream Horn", dict(windBright=.36, windDynamics=.4, windSlur=.45, **room(.34, .88, 3.6)), "Slow lines from very far away."),
("Stopped Horn", dict(windMute=MUTE["stopped"], windStage=.3), "The hand closes the bell: small, metallic, near."),
("Muted Horn", dict(windMute=MUTE["straight"]), "A quiet echo of the open horn."),
])
add("Solo Brass", "Cinematic", "Acoustic", solo("horn", **room(.28, .85, 3.2), windStage=.55), [
("Hero Horn", dict(windBright=.6, windDynamics=0.8, windHuman=.4), "The theme, alone, before everybody joins in."),
("Horn Over Water", dict(windBright=.4, windVibrato=.3, **echo(.14, 6, .4)), "Echoes that answer the horn."),
("Trembling Horn", dict(windFrill=FRILL["flutter"], windFrills=.5, windBright=.6), "Flutter tongue: danger is near."),
])
add("Solo Brass", "Orchestral", "Acoustic", solo("trombone", **HALL, windStage=.4), [
("Concert Trombone", {}, "The slide is only heard where two notes are slurred."),
("Noble Trombone", dict(windBright=.42, windDynamics=0.8, windSlur=.42, windVibrato=.4), "Hymns and slow themes."),
("Blazing Trombone", dict(windChamber=.25, windBright=.74, windDynamics=.8), "Loud and brassy, for the big moment."),
("Trombone in a Cup", dict(windMute=MUTE["cup"]), "Veiled and close."),
])
add("Solo Brass", "Jazz", "Acoustic", solo("trombone", **CLUB, windStage=.2), [
("Jazz Trombone", dict(windFrill=FRILL["feel"], windFrills=.5, windVibrato=.6, windSlur=.5), "Scoops and falls by feel."),
("Sliding Trombone", dict(windSlur=.85, windVibrato=.5), "Overlap two notes and the slide goes all the way between them."),
("Plunger Trombone", dict(windMute=MUTE["plunger"], modEnvA=.12, modEnvD=.4, modEnvS=.1, windFrill=FRILL["growl"], windFrills=.35, **mods(("modenv", "mute", 1), ("wheel", "mute", .8))), "Talks back at you: wah on every note."),
("Dub Trombone", dict(windBright=.42, windAir=.6, **echo(.3, 6, .55), **room(.18, .6, 2.4)), "One note and a long echo."),
("Falling Trombone", dict(windFrill=FRILL["fall"], windFrills=.6), "The slide drops away at the end of each note."),
])
add("Solo Brass", "Orchestral", "Acoustic", solo("basstrombone", **HALL, windStage=.4), [
("Bass Trombone", {}, "The floor of the trombones."),
("Menacing Bass Trombone", dict(windDynamics=.8, windBright=.76), "Low, loud and rattling."),
("Bass Trombone Muted", dict(windMute=MUTE["straight"]), "A dark buzz behind the scene."),
])
add("Solo Brass", "Indie", "Acoustic", solo("baritone", **ROOM), [
("Baritone Horn", {}, "Between horn and tuba: the tenor voice of a brass band."),
("Sunday Baritone", dict(windVibrato=.75, windBright=.42, windSlur=.42), "A bandstand on a Sunday, with a wide vibrato."),
("Sad Baritone", dict(windBright=.32, windAir=.7, windDynamics=.35, **room(.24, .7, 2.6)), "Quiet, a little breathless."),
])
add("Solo Brass", "Orchestral", "Acoustic", solo("tuba", **HALL, windStage=.35), [
("Concert Tuba", {}, "Round and big. Plays above the staff too."),
("Marching Tuba", dict(windEnds=.05, windDynamics=1, windBright=.72, windChamber=.75, **CLUB), "Short steps under a band."),
("Tuba Lullaby", dict(windBright=.35, windDynamics=.35, windVibrato=.4, windSlur=.42), "A soft low song."),
("Tuba Bass", dict(windStage=.1, windBright=.45, windHuman=.3, **STUDIO), "A bass line for a dry mix."),
("Grumbling Tuba", dict(windFrill=FRILL["growl"], windFrills=.5, windBright=.65), "In a bad mood."),
])

# ==== Solo woodwinds ============================================================================================================
add("Solo Woodwinds", "Orchestral", "Acoustic", solo("flute", **HALL, windStage=.4), [
("Concert Flute", dict(windDynamics=0.8), "The vibrato grows a moment after the note begins, as it does with players."),
("Low Flute", dict(windAir=.58, windBright=.42, windDynamics=.45), "For the lowest octave: breath and shadow."),
("Bird Flute", dict(windFrill=FRILL["trill"], windFrills=.6, windVibrato=.2), "Trills on every note, to a neighbor in your key."),
("Fluttering Flute", dict(windFrill=FRILL["flutter"], windFrills=.6), "Flutter tongue, for magic and insects."),
])
add("Solo Woodwinds", "Pop", "Acoustic", solo("flute", **STUDIO, windStage=.12), [
("Close Flute", dict(windAir=.57), "In front of the microphone, with all of its breath."),
("Lo-fi Flute", dict(windAir=.60, windVibrato=.7, saturation=4, **dirt(.25, 11, .4), **echo(.12)), "A flute on an old sampler, for beats."),
("Jazz Flute", dict(windFrill=FRILL["feel"], windFrills=.6, windAir=.59, **CLUB), "Rough edges and little slides."),
])
add("Solo Woodwinds", "Ambient", "Acoustic", solo("altoflute", **room(.26, .8, 3.2), windStage=.4), [
("Alto Flute", {}, "Darker and slower than the flute."),
("Alto Flute at Dusk", dict(windAir=.57, windSlur=.45, windVibrato=.4, **echo(.16, 6, .45)), "Long echoes over still water."),
("Bamboo Alto", dict(windAir=.66, windFrill=FRILL["scoop"], windFrills=.4, windVibrato=.8, windVibDelay=.6), "More wind than tone, and it bends into each note."),
("Alto Flute Close", dict(windStage=.1, windAir=.54, **STUDIO), "Dry and warm."),
])
add("Solo Woodwinds", "Orchestral", "Acoustic", solo("piccolo", **HALL, windStage=.45), [
("Concert Piccolo", {}, "The top of the orchestra."),
("Whistling Piccolo", dict(windVibrato=.1, windBright=.4, windAir=.35), "Nearly a whistle."),
("March Piccolo", dict(windVibrato=.2, windEnds=.1, windDynamics=.7, windBright=.6), "Quick, dry and cheerful."),
])
add("Solo Woodwinds", "Orchestral", "Acoustic", solo("oboe", **HALL, windStage=.38), [
("Concert Oboe", {}, "Everybody tunes to it."),
("Singing Oboe", dict(windVibrato=.75, windSlur=.42, windBright=.44), "Slow and tender."),
("Shepherd's Oboe", dict(windStage=.8, windFrill=FRILL["feel"], windFrills=.25, **room(.34, .88, 3.4)), "Out on a hill."),
("Snake Oboe", dict(windFrill=FRILL["scoop"], windFrills=.7, windVibrato=.8, windBright=.62), "Every note slides up from below."),
("Dry Oboe", dict(windStage=.08, windHuman=.4, **STUDIO), "Close, for a mix."),
])
add("Solo Woodwinds", "Cinematic", "Acoustic", solo("englishhorn", **HALL, windStage=.42), [
("English Horn", {}, "The oboe's darker cousin."),
("Lonely English Horn", dict(windStage=.8, windVibrato=.7, windSlur=.42, **room(.34, .9, 3.8)), "The slow tune that everybody remembers."),
("Desert Horn", dict(windFrill=FRILL["scoop"], windFrills=.5, windAir=.65, **echo(.16, 6, .4)), "Hot wind and distance."),
("Close English Horn", dict(windStage=.1, windBright=.46, **STUDIO), "Dry and near."),
])
add("Solo Woodwinds", "Orchestral", "Acoustic", solo("clarinet", **HALL, windStage=.38), [
("Concert Clarinet", {}, "No vibrato, as orchestras have it. Hollow below, clear above."),
("Whispering Clarinet", dict(windDynamics=.3, windBright=.3, windAir=.62), "It begins out of nothing."),
("Dancing Clarinet", dict(windEnds=.08, windDynamics=.7, windFrill=FRILL["feel"], windFrills=.3), "Light and quick."),
])
add("Solo Woodwinds", "Jazz", "Acoustic", solo("clarinet", **CLUB, windStage=.2), [
("Swing Clarinet", dict(windVibrato=.5, windFrill=FRILL["feel"], windFrills=.6, windBright=.58), "With scoops, falls and a grin."),
("Wedding Clarinet", dict(windFrill=FRILL["trill"], windFrills=.5, windBright=.68, windVibrato=.4), "Laughing and crying in turns."),
("Gliding Clarinet", dict(windSlur=.95), "Overlap two notes and it glides from one to the other."),
("Bedroom Clarinet", dict(windAir=.78, windBright=.38, windStage=.08, windDynamics=.35), "Soft, with the breath left in."),
])
add("Solo Woodwinds", "Cinematic", "Acoustic", solo("bassclarinet", **HALL, windStage=.35), [
("Bass Clarinet", {}, "Dark velvet, down to the cellar."),
("Bass Clarinet Shadows", dict(windDynamics=.35, windBright=.36, windAir=.6, **room(.3, .85, 3.4)), "Something moves in the corner."),
("Bass Clarinet Ostinato", dict(windEnds=.05, windDynamics=.7, windStage=.15, **CLUB), "Short repeated notes that push forward."),
("Barking Bass Clarinet", dict(windFrill=FRILL["growl"], windFrills=.5, windBright=.72, windDynamics=.8), "Free jazz at two in the morning."),
])
add("Solo Woodwinds", "Orchestral", "Acoustic", solo("bassoon", **HALL, windStage=.36), [
("Concert Bassoon", {}, "The bass of the woodwinds, with a tenor's heart."),
("Comic Bassoon", dict(windEnds=0, windDynamics=0.8, windBright=.56, windChamber=.35), "Dry little steps."),
("High Bassoon", dict(windVibrato=.7, windBright=.44, windAir=.62, windSlur=.42), "For the strained, beautiful top of its range."),
("Dark Bassoon", dict(windBright=.32, windDynamics=.4), "Under everything else."),
("Dry Bassoon", dict(windStage=.08, **STUDIO), "Close, for a mix."),
])
add("Solo Woodwinds", "Jazz", "Acoustic", solo("sopranosax", **CLUB, windStage=.22), [
("Soprano Sax", dict(windVibrato=.6), "Straight and clear."),
("Smooth Soprano Sax", dict(windVibrato=.75, windBright=.42, windSlur=.45, windFrill=FRILL["scoop"], windFrills=.25, **room(.24, .7, 2.6), **echo(.12, 5)), "The city at night, seen from above."),
("Searching Soprano Sax", dict(windBright=.66, windFrill=FRILL["feel"], windFrills=.7, windDynamics=.7), "Long restless runs."),
("Soprano Sax Far Off", dict(windStage=.9, windAir=.6, **room(.36, .9, 4)), "Heard through a valley."),
])
add("Solo Woodwinds", "Jazz", "Acoustic", solo("altosax", **CLUB, windStage=.2), [
("Alto Sax", dict(windVibrato=.6), "The plain, close sound."),
("Cool Alto Sax", dict(windDynamics=1, windVibrato=.35, windBright=.52, windAir=0.5, windChamber=.4), "Dry as a good joke."),
("Bebop Alto Sax", dict(windBright=.64, windDynamics=.7, windFrill=FRILL["feel"], windFrills=.4, windVibrato=.4), "Quick and sharp."),
("Classical Alto Sax", dict(windBright=.44, windVibrato=.55, windHuman=.4, windStage=.4, **HALL), "Clean and even."),
])
add("Solo Woodwinds", "Pop", "Acoustic", solo("altosax", **STUDIO, windStage=.12), [
("Funk Alto Sax", dict(windEnds=.05, windBright=.7, windDynamics=.7, windFrill=FRILL["feel"], windFrills=.35), "Short, tight and loud."),
("Eighties Sax Solo", dict(windBright=.66, windVibrato=.75, windFrill=FRILL["scoop"], windFrills=.45, **chorus(.25), **echo(.18, 3), **room(.24, .7, 2.6)), "Wind machine not included."),
("House Sax", dict(windBright=.6, windFrill=FRILL["feel"], windFrills=.4, **echo(.24, 3, .45), **room(.16, .6, 2)), "A riff over four on the floor."),
("Screaming Alto Sax", dict(windFrill=FRILL["growl"], windFrills=.8, windBright=.8, windDynamics=.8), "All the way."),
])
add("Solo Woodwinds", "Jazz", "Acoustic", solo("tenorsax", **CLUB, windStage=.2), [
("Tenor Sax", dict(windVibrato=.6), "The voice of the club."),
("Breathy Tenor Sax", dict(windDynamics=0.8, windAir=0.68, windBright=.34, windVibrato=.8, windVibDelay=.5, windSlur=.45, windChamber=.65), "More breath than note: the ballad sound."),
("Hard Tenor Sax", dict(windBright=.68, windDynamics=.75, windFrill=FRILL["feel"], windFrills=.4), "Big and direct."),
("Honking Tenor Sax", dict(windDynamics=.8, windFrill=FRILL["growl"], windFrills=.7, windBright=.72, windEnds=.05), "Rock and roll."),
("Late Tenor Sax", dict(windAir=.75, windBright=.4, windFrill=FRILL["scoop"], windFrills=.35, **room(.22, .7, 2.6), **echo(.14, 6)), "Chairs are on the tables already."),
])
add("Solo Woodwinds", "Hip-hop", "Acoustic", solo("tenorsax", **STUDIO, windStage=.1), [
("Dusty Tenor Loop", dict(windAir=.8, windBright=.38, saturation=5, **dirt(.3, 11, .4)), "From the bottom of a record box."),
("Slowed Sax", dict(windVibrato=.8, windSlur=.6, windBright=.3, **chorus(.3, 0, .2), **room(.3, .8, 3.4)), "Dragged and hazy."),
])
add("Solo Woodwinds", "Jazz", "Acoustic", solo("barisax", **CLUB, windStage=.2), [
("Baritone Sax", dict(windVibrato=.45), "Low, wide and friendly."),
("Bari Riff", dict(windEnds=.05, windBright=.64, windDynamics=.7), "Short notes that carry a horn section."),
("Growling Bari", dict(windDynamics=.8, windFrill=FRILL["growl"], windFrills=.6, windBright=.72), "Bad intentions."),
("Mellow Bari", dict(windBright=.34, windAir=.7, windVibrato=.6, windSlur=.42), "Slow and smoky."),
("Bari Bass Line", dict(windStage=.05, windHuman=.3, windBright=.52, windEnds=.12, **STUDIO), "Takes the place of the bass."),
])

# ==== Sections ==================================================================================================================
def group(who, **k): return ALONE | dict(windWho=WHO[who]) | k
add("Sections", "Orchestral", "Acoustic", group("trumpets", **HALL, windStage=.45), [
("Trumpet Section", {}, "Three trumpets in unison. Struck together, the keys of a chord get players of their own."),
("Bright Trumpet Section", dict(windBright=.7, windDynamics=.75), "Fanfares."),
("Muted Trumpet Section", dict(windMute=MUTE["straight"]), "Needles over the orchestra."),
("Fluttering Trumpets", dict(windFrill=FRILL["flutter"], windFrills=.6, windMute=MUTE["straight"]), "Muted flutter tongue, for unrest."),
("Trumpets Far Away", dict(windStage=1, windBright=.4, **room(.36, .92, 3.8)), "A city behind the hills."),
])
add("Sections", "Orchestral", "Acoustic", group("horns", **HALL, windStage=.55), [
("Horn Section", {}, "Three horns, warm and wide."),
("Horns Bells Up", dict(windBright=.74, windDynamics=.8), "Loud, with the bells in the air."),
("Horn Choir", dict(windBright=.38, windDynamics=0.8, windPlayers=.7, windSlur=.42, **CHURCH), "Slow chords in a large church."),
("Stopped Horn Section", dict(windMute=MUTE["stopped"]), "Metal and spite."),
("Soft Horn Chords", dict(windBright=.34, windDynamics=.3, windEnds=.55), "A bed under a melody."),
])
add("Sections", "Orchestral", "Acoustic", group("trombones", **HALL, windStage=.45), [
("Trombone Section", {}, "Three trombones, and two basses under them."),
("Solemn Trombones", dict(windBright=.36, windDynamics=.4, windSlur=.42, **CHURCH), "A chorale for the dead."),
("Trombones of Doom", dict(windChamber=.4, windDynamics=.65, windBright=.78, windPlayers=.7), "Low, loud, many."),
("Trombones in Buckets", dict(windMute=MUTE["bucket"], windStage=.2, **CLUB), "Behind a crooner."),
("Sliding Trombones", dict(windFrill=FRILL["fall"], windFrills=.6, windStage=.2, **CLUB), "All of them fall off together, nearly."),
])
add("Sections", "Cinematic", "Acoustic", group("brass", **HALL, windStage=.5), [
("Full Brass", dict(windDynamics=0.8), "Tuba to trumpets over the whole keyboard. Each key has the instruments that would play it."),
("Epic Brass", dict(windChamber=.3, windBright=.7, windDynamics=.85, windPlayers=.8, **room(.26, .88, 3.4)), "More of everybody."),
("Brass Swells", dict(windDynamics=.5, windEnds=.5, windBright=.55, modEnvA=1.6, modEnvD=2, modEnvS=.7, **mods(("modenv", "blow", .35))), "Each chord grows by itself."),
("Quiet Brass", dict(windBright=.34, windDynamics=.3), "Held breath before the storm."),
("Brass Staccato", {f"windLane{i}": LANE["staccato"] for i in range(1, 17)} | dict(windDynamics=.75, windBright=.6), "Every note is short, however long the key is down."),
("Brass Stabs", {f"windLane{i}": LANE["accented"] for i in range(1, 17)} | dict(windDynamics=.7, windBright=.7, windEnds=.05), "Accents, for the cuts."),
("Trembling Brass", dict(windFrill=FRILL["flutter"], windFrills=.7, windBright=.66), "All of them flutter: disaster."),
("Muted Brass", dict(windMute=MUTE["cup"], windStage=.35), "A whole section with cups."),
("Brass in the Church", dict(windStage=.9, windBright=.46, **CHURCH), "Gallery to gallery."),
("Brass Band", dict(windVibrato=.8, windBright=.44, windPlayers=.65, **ROOM), "Wide vibrato, polished shoes."),
])
add("Sections", "Pop", "Acoustic", group("pophorns", **STUDIO, windStage=.15), [
("Pop Horns", dict(windBright=0.62, windDynamics=0.8), "Trumpet, two saxes and a trombone. The section of a thousand records."),
("Tight Horn Stabs", {f"windLane{i}": LANE["staccato"] for i in range(1, 17)} | dict(windBright=.68, windDynamics=.6, windEnds=0), "Always short."),
("Soul Horns", dict(windVibrato=.65, windBright=.48, windFrill=FRILL["feel"], windFrills=.4, saturation=3), "Lazy and warm, a little tape."),
("Falling Horns", dict(windFrill=FRILL["fall"], windFrills=.55, windBright=.62), "Every chord ends with a fall."),
("Shaking Horns", dict(windFrill=FRILL["shake"], windFrills=.5, windBright=.68), "Lip shakes for the last chord of the night."),
("Disco Horns", dict(windBright=.72, windEnds=.05, windDynamics=.6, **chorus(.18), **echo(.12, 2)), "Four on the floor, white suits."),
("Ska Horns", dict(windBright=.62, windVibrato=.3, windHuman=.75, windTuning=.2, **ROOM), "A little out of tune and very happy."),
("Scooping Horns", dict(windFrill=FRILL["scoop"], windFrills=.5), "They lean into every chord."),
])
add("Sections", "Jazz", "Acoustic", group("saxes", **CLUB, windStage=.25), [
("Big Band Saxes", dict(windVibrato=.6), "Two altos, two tenors and a baritone."),
("Velvet Saxes", dict(windVibrato=.85, windBright=.34, windAir=.65, windSlur=.45), "Wide vibrato, slow dance."),
("Shouting Saxes", dict(windBright=.72, windDynamics=.8, windFrill=FRILL["feel"], windFrills=.4), "The last chorus."),
("Sax Riffs", dict(windEnds=.04, windBright=.6, windDynamics=.7), "Short and together."),
("Growling Saxes", dict(windFrill=FRILL["growl"], windFrills=.5, windBright=.66), "Dirty as it gets."),
("Swelling Saxes", dict(windEnds=.45, modEnvA=.9, modEnvD=1.5, modEnvS=.6, **mods(("modenv", "blow", .3))), "Every chord leans forward."),
])
add("Sections", "Jazz", "Acoustic", group("saxquartet", **ROOM, windStage=.3), [
("Sax Quartet", dict(windDynamics=0.8, windVibrato=.45), "Soprano, alto, tenor and baritone, one voice each. Play up to four notes."),
("Sax Quartet Soft", dict(windBright=.36, windDynamics=.35, windVibrato=.4, windAir=.6), "Under a singer."),
("Minimal Sax Quartet", dict(windVibrato=0, windHuman=.3, windEnds=.05, windBright=.56), "For patterns that go on and on."),
("Sax Quartet in a Tunnel", dict(windStage=.9, **room(.42, .9, 4.6)), "Four players and a lot of concrete."),
])
add("Sections", "Orchestral", "Acoustic", group("quintet", **ROOM, windStage=.35), [
("Wind Quintet", {}, "Flute, oboe, clarinet, horn and bassoon. Each takes the note that suits it."),
("Playful Quintet", dict(windEnds=.05, windDynamics=.7, windFrill=FRILL["feel"], windFrills=.25), "Light and short."),
("Pastoral Quintet", dict(windDynamics=0.8, windStage=.6, windBright=.42, windSlur=.42, **HALL), "Meadows, slowly."),
("Dry Quintet", dict(windStage=.08, windHuman=.35, **STUDIO), "Close microphones."),
])
add("Sections", "Orchestral", "Acoustic", group("winds", **HALL, windStage=.42), [
("Orchestral Woodwinds", {}, "Two of each over the whole keyboard, piccolo to bassoon."),
("Woodwind Chords", dict(windBright=.4, windDynamics=.35, windEnds=.5), "Soft and blended."),
("Woodwind Flurry", dict(windEnds=.05, windDynamics=.7, windBright=.58, windHuman=.35), "Fast runs."),
("Trilling Woodwinds", dict(windFrill=FRILL["trill"], windFrills=.6), "Every note trills to a neighbor in your key."),
("Woodwinds in the Mist", dict(windStage=1, windAir=.75, windBright=.34, **CHURCH), "Early morning."),
("Woodwind Staccato", {f"windLane{i}": LANE["staccato"] for i in range(1, 17)} | dict(windDynamics=.7), "Every note is short."),
])
add("Sections", "Indie", "Acoustic", solo("clarinet", **ROOM, windStage=.35) | dict(windPlayers=.72), [
("Clarinet Choir", {}, "Several clarinets on each note."),
("Flute Choir", dict(windWho=WHO["flute"], windAir=.54, **HALL), "Several flutes on each note."),
("Oboe Band", dict(windWho=WHO["oboe"], windVibrato=.3), "Several oboes: a small, bright organ."),
("Low Clarinets", dict(windWho=WHO["bassclarinet"], windBright=.42), "Several bass clarinets, dark and even."),
("Bassoon Band", dict(windWho=WHO["bassoon"]), "Several bassoons, for low chords."),
("Flugelhorn Choir", dict(windWho=WHO["flugel"], windBright=.42, windVibrato=.4, **HALL), "Several flugelhorns, all velvet."),
("Tuba Quartet", dict(windWho=WHO["tuba"], windPlayers=.55, windBright=.42), "Low chords that do not hurt."),
])

add("Sections", "Cinematic", "Acoustic", group("horns", **room(.3, .9, 3.6), windStage=.6), [
("Horns and Horizon", dict(windPlayers=.85, windBright=.55, windDynamics=.65), "Six horns and a wide view."),
("Trombone Sunrise", dict(windWho=WHO["trombones"], windDynamics=.35, windBright=.44, windEnds=.55), "Low chords that grow warm."),
("Flutes in Glass", dict(windWho=WHO["flute"], windPlayers=.6, windVibrato=.2, windBright=.55), "A few flutes with hardly any vibrato."),
("Reed Choir", dict(windWho=WHO["englishhorn"], windPlayers=.65, windVibrato=.35, windBright=.4), "Several English horns, for sorrow."),
("Bari Wall", dict(windWho=WHO["barisax"], windPlayers=.7, windBright=.66, windDynamics=.7, windStage=.25), "Several baritone saxes at once."),
("Trumpets in Cups", dict(windWho=WHO["trumpets"], windMute=MUTE["cup"], windVibrato=.5, windStage=.3), "Soft, close and slightly nasal."),
("Harmon Trio", dict(windWho=WHO["trumpets"], windMute=MUTE["harmon"], windVibrato=.3, windStage=.25), "Three harmon mutes in close chords."),
("Legato Brass", {f"windLane{i}": LANE["slurred"] for i in range(1, 17)} | dict(windWho=WHO["brass"], windBright=.46, windDynamics=.45), "No tongue at all between the chords."),
("Double Tongued Trumpets", {f"windLane{i}": LANE["double"] for i in range(1, 17)} | dict(windWho=WHO["trumpets"], windBright=.62), "For repeated notes that run."),
])

# ==== Pipe organ ================================================================================================================
def organ(**k): return ALONE | dict(windWho=WHO["organ"], windStage=.6) | k
add("Pipe Organ", "Church", "Acoustic", organ(**CHURCH), [
("Principal Chorus", stops(principal8=1, octave4=.9, octave2=.8, mixture=.6, subbass=.9) | dict(orgChiff=.8, orgSpeech=.35), "The bright ground of every organ. Keys under C3 get the pedal too."),
("Full Organ", stops(bourdon16=.7, principal8=1, flute8=.5, octave4=1, quint=.7, octave2=1, mixture=1, trumpet8=.9, subbass=1, open32=.8, trombone16=1) | dict(orgChiff=.8, orgSpeech=.35), "Everything that is loud."),
("Hymn Organ", stops(principal8=.9, gedackt8=.7, octave4=.8, octave2=.4, subbass=.9), "To sing with."),
("Principal 8 Alone", stops(principal8=1), "The organ's own voice, one pipe to a key."),
("Soft Flutes", stops(flute8=1, flute4=.6, subbass=.5), "Quiet and round."),
("Flutes and Tremulant", stops(flute8=1, flute4=.7, subbass=.4) | dict(orgTremulant=.5), "The slow movement."),
("Gedackt 8", stops(gedackt8=1) | dict(orgChiff=.8, orgSpeech=.35), "One stopped rank with a clear start to every note."),
("Little Chamber Organ", stops(gedackt8=1, flute4=.7, octave2=.5) | dict(orgChiff=.8, orgSpeech=.35, windStage=.2, orgSplit=0, **ROOM), "For playing along with strings."),
("Voix Celeste", stops(celeste8=1, gamba8=.5, subbass=.5) | dict(orgSwell=.7), "Two soft ranks that beat against each other."),
("Gamba and Bourdon", stops(gamba8=1, bourdon16=.7, subbass=.6), "Strings with a shadow."),
("Solo Trumpet Stop", stops(trumpet8=1, principal8=.4, octave4=.3) | dict(orgSplit=0), "A tune over another hand."),
("Oboe Stop", stops(oboe8=1, flute8=.5) | dict(orgTremulant=.3, orgSplit=0), "A small reed for a melody."),
("Trumpet Tune", stops(principal8=1, octave4=.9, octave2=.7, mixture=.5, trumpet8=1, subbass=.9) | dict(orgChiff=.8, orgSpeech=.35), "Brides come in."),
("Toccata Organ", stops(bourdon16=.6, principal8=1, octave4=1, quint=.6, octave2=1, mixture=1, trumpet8=.7, subbass=1, open32=.6, trombone16=.8) | dict(orgChiff=.85, orgSpeech=.3, **room(.36, .95, 5.5)), "Fast hands in a big room."),
("Quint Color", stops(gedackt8=1, quint=.8, flute4=.4, subbass=.4), "A twelfth over the tone: hollow and nasal."),
("Cornet", stops(flute8=1, flute4=.8, quint=.8, octave2=.7) | dict(orgChiff=.8, orgSpeech=.35, orgSplit=0), "Old solo color from the first five overtones."),
("Bells of the Mixture", stops(mixture=1, gedackt8=.5, octave2=.4) | dict(orgChiff=.8, orgSpeech=.35), "Glitter at the top."),
("Deep Pedal", stops(subbass=1, open32=1, bourdon16=.6) | dict(orgSplit=84), "Only the low pipes, over the whole keyboard."),
("Pedal Reeds", stops(trombone16=1, subbass=.8, open32=.5) | dict(orgSplit=84), "The big reeds in the floor."),
("Swell Reeds, Shut", stops(trumpet8=1, oboe8=.8, octave4=.6, subbass=.6) | dict(orgSwell=.15), "Reeds behind closed shutters. A breath controller opens them."),
("Meditation", stops(celeste8=.8, flute8=.6, open32=.5, subbass=.6) | dict(orgSwell=.5, orgTremulant=.15, **room(.42, .95, 6.5)), "Slow chords for a long evening."),
("Echo Organ", stops(flute8=1, gamba8=.5) | dict(windStage=1, orgSwell=.6, **room(.5, .95, 5)), "Behind the altar, up under the roof."),
])
add("Pipe Organ", "Church", "Classic", organ(**CHURCH), [
("Old Village Organ", stops(principal8=1, gedackt8=.8, octave4=.7, octave2=.6) | dict(orgWind=.9, orgMistuned=.95, orgAir=.7, orgChiff=.7, **ROOM), "Tired bellows, honest pipes."),
("Baroque Organ", stops(principal8=.9, gedackt8=.8, octave4=1, octave2=.9, mixture=.8, subbass=.8) | dict(orgChiff=.85, orgSpeech=.35, orgWind=.5, windBright=.58), "Clear starts and a living wind."),
("Romantic Organ", stops(bourdon16=.8, principal8=1, flute8=1, gamba8=.8, octave4=.6, trumpet8=.4, subbass=1, open32=.6) | dict(orgChiff=.2, orgSpeech=.7, windBright=.42, orgSwell=.8), "Dark, broad and slow."),
("French Reeds", stops(principal8=1, octave4=.8, trumpet8=1, oboe8=.7, mixture=.6, subbass=1, trombone16=1, bourdon16=.6) | dict(orgChiff=.8, orgSpeech=.35, orgSwell=.9, **room(.4, .95, 6)), "Fire from the back wall."),
("Broken Bellows", stops(principal8=1, flute8=.8, octave4=.8) | dict(orgWind=1, orgMistuned=1, orgTremulant=.2, orgTremRate=2.9, orgAir=.9), "Somebody should look at this organ."),
("Regal", stops(oboe8=1, gedackt8=.4, octave2=.5) | dict(orgSplit=0, windStage=.15, windBright=.62, **ROOM), "Small and buzzing, for a table."),
])
add("Pipe Organ", "Cinematic", "Unique", organ(**room(.36, .95, 5.5)), [
("Space Organ", stops(bourdon16=1, flute8=.8, octave2=.6, open32=1, subbass=1) | dict(orgSplit=60, orgChiff=.2, orgSpeech=.8, **echo(.12, 6, .4)), "Slow arpeggios among the stars."),
("Haunted Organ", stops(gamba8=1, quint=.7, trumpet8=.4, subbass=.8) | dict(orgTremulant=.8, orgTremRate=6.6, orgMistuned=1, orgWind=.8), "It plays by itself at midnight."),
("Organ Swell", stops(principal8=1, octave4=.8, celeste8=.8, trumpet8=.5, subbass=.8, open32=.6) | dict(orgSpeech=1, windDynamics=0, orgSwell=.6, orgChiff=0), "Soft and without edges."),
("Icy Organ", stops(octave2=1, mixture=.8, flute4=.8) | dict(orgSplit=0, orgSwell=.8), "Only the small pipes."),
("Monolith", stops(open32=1, trombone16=1, subbass=1, bourdon16=1, principal8=1) | dict(orgSplit=72, windBright=.55), "A wall that hums."),
("Organ and Its Shadow", stops(flute8=1, celeste8=.7, subbass=.6) | dict(granMix=.3, granFrom=2, granPitch=-12, xyX=.7), "Grains of the pipes, an octave below."),
])
add("Pipe Organ", "Ambient", "Morphing", organ(**room(.4, .95, 6)) | dict(xyY=.45, hybBreath=1, sawLevel=.7, subLevel=.4, detune=7, cutoff=1200, ampAttack=.8, ampRelease=2.4, ensMix=.6), [
("Cathedral Machine", stops(principal8=.7, flute8=1, gedackt8=.6, celeste8=.8, subbass=.8) | dict(orgWind=.7, orgTremulant=.15), "Pipes and a slow synth on the same bellows."),
("Organ Under Water", stops(flute8=1, bourdon16=.7, subbass=.7) | dict(cutoff=600, orgTremulant=.4, orgTremRate=3, **phaser(.4)), "The tremulant is a wave."),
("Glass Organ", stops(flute4=1, octave2=.7, gedackt8=.5) | dict(sawLevel=.4, cutoff=3200, resonance=.14, orgSplit=0), "Small pipes and a thin bright pad."),
("Church in the Clouds", stops(celeste8=1, flute8=.7, flute4=.4) | dict(granMix=.3, granPitch=12, granFrom=2, xyX=.75, orgSplit=0), "The pipes turn to mist an octave higher."),
("Dark Nave", stops(bourdon16=1, subbass=1, open32=.8, gamba8=.5) | dict(cutoff=500, subLevel=.8, orgSplit=60), "Low, slow, no windows."),
("Hammering Nave", stops(principal8=1, octave4=.9, mixture=.6, subbass=.9) | dict(sawLevel=.8, cutoff=2600, **gate("9.6.9.6.9.6.9.69"), hybBreath=.4), "An organ through a trance gate."),
])

# ==== Hybrids ===================================================================================================================
def both(who, **k): return BOTH | dict(windWho=WHO[who], windPlayers=.5 if WHO[who] >= 40 else 0) | k
add("Hybrids", "Cinematic", "Unique", both("horn", **HALL), [
("Synth Through a Horn", dict(xyY=0, hybBreath=1, hybHorn=1, hybBrass=.8, sawLevel=1, subLevel=.2, detune=4, cutoff=5200, ampAttack=.03, ampRelease=.4, ensMix=.15), "No player is heard: a saw blown through a French horn, breathing as a horn player does."),
("Trumpet Start, Glass Body", dict(windWho=WHO["trumpet"], hybStart=1, hybStartTime=.3, sawLevel=.5, subLevel=.5, detune=9, cutoff=2200, resonance=.12, filterEnvAmt=1.4, ampAttack=.25, ampRelease=2.2, ensMix=.7, **echo(.16)), "A trumpet's tongue starts each note, and a soft synth goes on with it."),
("Trombones Say Ah", dict(windDynamics=.45, windWho=WHO["trombone"], windPlayers=.6, xyY=.8, windOther=OTHER["ah"], toneMorph=.2, **mods(("breath", "morph", .75)), sawLevel=.6, cutoff=1100, hybBreath=1, ampAttack=.1, ampRelease=.8), "The tone leans toward a sung vowel as they play louder."),
("Clarinet to Saw", dict(windWho=WHO["clarinet"], xyY=1, windOther=OTHER["saw"], toneMorph=.0, **mods(("wheel", "morph", 1))), "The mod wheel turns the clarinet's tone into a saw. The fingers and the breath stay."),
("Horn of Glass", dict(xyY=1, windOther=OTHER["glass"], toneMorph=.75, windVibrato=.4), "A horn player blows something that is not there."),
("Flute of Sines", dict(windWho=WHO["flute"], xyY=1, windOther=OTHER["soft"], toneMorph=.8, windAir=.59, **echo(.16, 6)), "Only breath and one pure tone."),
("Electric Trumpet", dict(windWho=WHO["trumpet"], xyY=.85, windOther=OTHER["pulse"], toneMorph=.6, **dirt(.25), **echo(.2, 3)), "Thin, wired and proud."),
("Tenor Machine", dict(windWho=WHO["tenorsax"], xyY=.7, windOther=OTHER["square"], toneMorph=.45, hybBreath=1, hybHorn=.6, sawLevel=.8, cutoff=2600, ampAttack=.01, ampRelease=.25, ensMix=.2), "Half sax, half circuit."),
("Choir of Trumpets", dict(windWho=WHO["trumpets"], xyY=1, windOther=OTHER["oo"], toneMorph=.65, windBright=.45, **CHURCH), "Three trumpets that sing oo."),
("Oboe and Its Double", dict(windWho=WHO["oboe"], xyY=.5, hybBreath=1, sawLevel=0, subLevel=1, cutoff=1800, ampAttack=.02, ampRelease=.4, ensMix=0), "A synth an octave below follows every move of the oboe."),
("Bassoon Robot", dict(windWho=WHO["bassoon"], xyY=1, windOther=OTHER["square"], toneMorph=.7, windHuman=0, windVibrato=0, windEnds=0), "Exact and hollow."),
("Reeds From Nowhere", dict(windWho=WHO["englishhorn"], xyY=.9, windOther=OTHER["ah"], toneMorph=.5, toneLfoRate=.12, toneLfoDepth=.8, windVibrato=.7, granMix=.18, granPitch=12, granFrom=2), "An English horn that slowly becomes a voice, and comes back."),
])
add("Hybrids", "Pop", "Unique", both("pophorns", **STUDIO), [
("Synth Brass and Horns", dict(xyY=.6, sawLevel=1, subLevel=.1, detune=8, cutoff=1800, **fenv(2.2, .06, .5, .5), **env(.03, .3, .9, .25), hybBreath=.5, ensMix=.35), "The eighties pad of brass, with real lungs in it."),
("Horns Plus Octave Saw", dict(xyY=.55, sawLevel=.6, subLevel=1, cutoff=2600, **env(.005, .3, .8, .15), hybBreath=.8, ensMix=.1), "Bigger from below."),
("Vocoder Horns", dict(xyY=1, windOther=OTHER["ah"], toneMorph=.55, toneLfoRate=.2, toneLfoDepth=.6, **chorus(.3, 1)), "The section turns its vowels."),
("Saxes in a Bell Jar", dict(windWho=WHO["saxes"], xyY=.4, hybHorn=1, hybBell=1 + WHO["barisax"], hybBreath=1, sawLevel=1, cutoff=4000, **env(.01, .2, 1, .2), ensMix=.15), "A saw blown through a baritone sax, with the section around it."),
("Trumpet Laser", dict(windWho=WHO["trumpet"], windPlayers=0, xyY=.6, hybStart=.8, hybStartTime=.12, sawLevel=1, detune=10, cutoff=5200, **fenv(2, .005, .3, .4), **env(.005, .3, .8, .3), hybBreath=.3, **echo(.18, 3)), "A real tongue in front of a big saw."),
("Flute Pluck", dict(windWho=WHO["flute"], windPlayers=0, hybStart=1, hybStartTime=.12, sawLevel=.2, subLevel=.9, cutoff=2400, **env(.01, .7, .15, .7), hybBreath=0, ensMix=.3, **echo(.2, 3)), "A breath, then a round pluck."),
("Muted Trumpet Keys", dict(windWho=WHO["trumpet"], windPlayers=0, windMute=MUTE["harmon"], hybStart=.9, hybStartTime=.2, sawLevel=.6, subLevel=.4, cutoff=1500, **env(.005, .9, .3, .4), hybBreath=.1), "Harmon mute in front, electric piano behind."),
("Sub Tuba", dict(windWho=WHO["tuba"], windPlayers=0, xyY=.5, sawLevel=0, subLevel=1, cutoff=700, hybBreath=.9, **env(.01, .3, 1, .15), ensMix=0), "A tuba with a sine cellar."),
])
add("Hybrids", "House", "Unique", both("saxes", **CLUB), [
("House Sax Stabs", dict(xyY=.8, windPlayers=.8, windBright=.72, windDynamics=.65, windFrill=FRILL["growl"], windFrills=.35, windStage=.12, hybBreath=.9, hybHorn=.8, hybBrass=.7, hybBell=1 + WHO["barisax"], sawLevel=.7, subLevel=.35, detune=7, cutoff=2600, **env(.005, .3, .8, .12), **dirt(.22, 3, .3), **echo(.12)), "Saxes that growl, with a synth blown through a baritone sax under them."),
("Plunger Synth", dict(windWho=WHO["trombone"], windPlayers=0, xyY=.3, windMute=MUTE["plunger"], hybHorn=1, hybBell=1 + WHO["trombone"], hybBrass=.7, sawLevel=1, cutoff=6000, lfo1Sync=1, lfo1Div=6, **mods(("lfo1", "mute", .5), ("wheel", "mute", .8)), windMuteOpen=.5, hybBreath=.6, **env(.005, .2, 1, .15)), "The plunger goes wah in time with the song."),
("Filtered Horn Loop", dict(windWho=WHO["pophorns"], xyY=.75, sawLevel=.8, cutoff=900, hybBreath=.6, saturation=5, lfo1Rate=.12, **mods(("lfo1", "cutoff", .4)), **phaser(.3)), "Chords from a record that never was."),
("Acid Clarinet", dict(windWho=WHO["clarinet"], windPlayers=0, xyY=.45, windOther=OTHER["square"], toneMorph=.6, sawLevel=1, resonance=.2, cutoff=500, **fenv(3.4, .005, .25, .1), **env(.005, .2, .8, .08), windSlur=.8, hybBreath=.3, **dirt(.35), **echo(.18, 3)), "Overlap the notes and it slides."),
])
add("Hybrids", "Ambient", "Morphing", both("horns", **CHURCH), [
("Slow Metamorphosis", dict(xyY=1, windOther=OTHER["bars"], toneMorph=.5, toneLfoRate=.05, toneLfoDepth=1, windLungs=0), "Horns become an electric organ and horns again, once in twenty seconds."),
("Bassoon to Trumpet", dict(windWho=WHO["bassoon"], xyY=1, windOther=OTHER["trumpet"], toneMorph=0, **mods(("wheel", "morph", 1), ("pressure", "morph", .6))), "The mod wheel or the pressure of a key moves the tone from one to the other."),
("Flute to Horn", dict(windWho=WHO["flute"], xyY=1, windOther=OTHER["horn"], toneMorph=.5, toneEnvSrc=3, toneEnvAmt=.5, modEnvA=2.5, modEnvD=3, modEnvS=.6), "Each long note starts as a flute and darkens."),
("Two Reeds in One", dict(windWho=WHO["oboe"], xyY=1, windOther=OTHER["clarinet"], toneMorph=.5), "Exactly between an oboe and a clarinet."),
("Sax to Voice", dict(windWho=WHO["altosax"], xyY=1, windOther=OTHER["oo"], toneMorph=.3, toneLfoRate=.08, toneLfoDepth=.7, windVibrato=.7), "It tries to say something."),
("Breath Becomes Pad", dict(windWho=WHO["altoflute"], hybStart=.9, hybStartTime=1.2, sawLevel=.8, subLevel=.4, detune=8, cutoff=1400, ampAttack=1.2, ampRelease=3, hybBreath=.2, ensMix=.7, windAir=.60), "An alto flute that slowly turns into a warm pad."),
("Pad Becomes Horn", dict(windWho=WHO["horn"], hybStart=-1, hybStartTime=1.6, sawLevel=.8, cutoff=1100, ampAttack=.3, ampRelease=2, hybBreath=0, ensMix=.6), "The pad comes first, and somebody was playing all along."),
])

# ==== Pads ======================================================================================================================
def pad(who, **k): return both(who) | dict(windPlayers=.6, windLungs=.15, windEnds=.7, sawLevel=1, subLevel=.35, detune=7, cutoff=1400, filterEnvAmt=.5, fAttack=.8, **env(.5, .6, .9, 1.8), ensMix=.6) | k
add("Pads", "Ambient", "Unique", pad("horns", **CHURCH), [
("Breathing Brass Pad", dict(windDynamics=0.8, hybBreath=.8, hybHorn=.35, hybBell=1 + WHO["horn"], cutoff=1500, **HALL), "A horn section and an analog pad on one breath."),
("Warm Horn Blanket", dict(xyY=.6, cutoff=900, windBright=.38), "Soft and low, to lie under everything."),
("Flute Fog", dict(windWho=WHO["flute"], xyY=1, granMix=.36, granFrom=2, granPitch=12, grainSize=.45, granSpread=1.2, xyX=.8, windAir=.57, ensMix=0), "Flutes cut into grains an octave higher behind them."),
("Clarinet Sea", dict(windWho=WHO["clarinet"], xyY=.75, cutoff=800, windBright=.4, granMix=.2, granPitch=-12), "Dark waves, slowly."),
("Endless Low Brass", dict(windWho=WHO["trombones"], xyY=.8, windOther=OTHER["bars"], toneMorph=.5, toneLfoRate=.09, toneLfoDepth=1, windLungs=0, cutoff=700, subLevel=.8, sawLevel=.4, ampAttack=2, ampRelease=3), "A drone that never needs air."),
("Saxophone Clouds", dict(windWho=WHO["saxes"], xyY=.7, windAir=.8, windBright=.32, granMix=.25, granPitch=12, xyX=.7, cutoff=1200), "All breath, hardly any edges."),
("Northern Winds", dict(windWho=WHO["winds"], xyY=.8, windOther=OTHER["glass"], toneMorph=.4, toneLfoRate=.07, toneLfoDepth=.6, cutoff=1800, windStage=.8), "Woodwinds with ice in them."),
("Alto Flute Lake", dict(windWho=WHO["altoflute"], xyY=.8, windAir=.59, cutoff=1000, **echo(.18, 6, .5)), "Still water, long echoes."),
("Horns Under Ice", dict(xyY=.7, windMute=MUTE["stopped"], cutoff=700, **phaser(.35, .06), granMix=.2), "Far below, metal moves."),
("Oboe Haze", dict(windWho=WHO["oboe"], xyY=.7, windOther=OTHER["oo"], toneMorph=.5, cutoff=1500, **chorus(.3)), "Oboes with their mouths half closed."),
])
add("Pads", "Cinematic", "Unique", pad("brass", **room(.3, .88, 3.8)), [
("Titan Pad", dict(windDynamics=.45, windChamber=.3, xyY=.6, windBright=.6, cutoff=2200, hybHorn=.5, hybBrass=.6, windPlayers=.8), "Big, slow, with an edge when you play hard."),
("Rising Brass Pad", dict(modEnvA=2.8, modEnvD=2, modEnvS=.8, **mods(("modenv", "blow", .3), ("modenv", "cutoff", .5)), windDynamics=.4, cutoff=900), "Every chord grows for three seconds."),
("Bassoon Abyss", dict(windWho=WHO["bassoon"], xyY=.6, cutoff=500, subLevel=.9, windBright=.4, granMix=.25, granPitch=-12), "Low chords for bad news."),
("Vowel Brass Pad", dict(xyY=.85, windOther=OTHER["ah"], toneMorph=.5, toneLfoRate=.06, toneLfoDepth=.8), "The brass opens and closes its mouth."),
("Reeds and Rust", dict(windWho=WHO["bassclarinet"], xyY=.6, hybHorn=.7, hybBrass=1, cutoff=2600, **dirt(.25, 7, .3)), "Old machines, still warm."),
("Quintet Halo", dict(windWho=WHO["quintet"], windPlayers=.5, xyY=.7, cutoff=2400, resonance=.14, granMix=.22, granPitch=12, granFrom=2), "Five players with a glow around them."),
("Slow Dawn", dict(windWho=WHO["horns"], ampAttack=2.5, cutoff=700, **fenv(2, 3, 3, .8, 2), windDynamics=.3, hybStart=-.7, hybStartTime=2.5), "The synth first, then light, then horns."),
("Tuba Mountains", dict(windWho=WHO["tuba"], xyY=.65, cutoff=800, windPlayers=.55), "Broad and dark."),
])
add("Pads", "Trance", "Unique", pad("trumpets", **HALL), [
("Trumpet Supersaw Pad", dict(xyY=.35, sawLevel=1, detune=12, synSection=1, cutoff=4200, windBright=.5, ensMix=.5, hybBreath=.3), "Wide saws with lungs behind them."),
("Anthem Horn Pad", dict(windDynamics=0.8, windWho=WHO["horns"], xyY=.45, detune=11, synSection=1, cutoff=3200, hybBreath=.4, **echo(.12)), "For the breakdown."),
("Euphoric Reeds", dict(windWho=WHO["clarinet"], xyY=.6, windOther=OTHER["saw"], toneMorph=.5, toneLfoRate=.1, toneLfoDepth=.6, detune=10, cutoff=3600), "Clarinets on their way to a saw."),
("Gated Brass Pad", dict(windWho=WHO["brass"], xyY=.5, cutoff=3000, **gate("9.69.69.9.69.696"), hybBreath=.3), "Chopped in time with the song."),
])
add("Pads", "Indie", "Unique", pad("flute", **HALL), [
("Mellow Flute Tape", dict(windWho=WHO["flute"], xyY=.75, saturation=5, windVibrato=.6, cutoff=1100, drift=.8, **dirt(.2, 4, .3)), "Flutes on worn tape."),
("Paper Flutes", dict(xyY=.85, windAir=1, windBright=.3, cutoff=900), "Thin, light and full of air."),
("Velvet Flugelhorns", dict(windWho=WHO["flugel"], xyY=.65, windBright=.4, cutoff=1000), "Late summer evening."),
("Bari Drone", dict(windWho=WHO["barisax"], xyY=.75, windLungs=0, cutoff=700, windBright=.42), "One low sax that never stops."),
("Baritone Horn Haze", dict(windWho=WHO["baritone"], xyY=.7, **chorus(.35, 1, .3), cutoff=1100), "A brass band behind a curtain."),
("Soprano Shimmer", dict(windWho=WHO["sopranosax"], xyY=.7, granMix=.3, granPitch=12, granFrom=2, xyX=.75, windBright=.4, cutoff=2000), "Soprano saxes with sparks above them."),
])

# ==== Leads =====================================================================================================================
def lead(who, **k): return both(who) | dict(windPlayers=0, sawLevel=1, subLevel=.2, detune=5, cutoff=4200, **env(.005, .3, .9, .2), ensMix=.1, hybBreath=.9, windVibrato=.6, windSlur=.5) | ROOM | k
PUNCH = dict(detune=12, synSection=1, cutoff=3800, hybBreath=.3) | env(.005, .35, .72, .16) | fenv(2.2, .005, .16, .35, .15)   # the saw of Trumpet Saw Lead, approved
add("Leads", "Trance", "Unique", lead("trumpet"), [
("Trumpet Saw Lead", dict(xyY=.62, windBright=.68, windDynamics=.8, windFrill=FRILL["growl"], windFrills=.2, windVibrato=.55, hybBreath=.3, hybHorn=.15, hybBrass=.2, hybBell=1 + WHO["trumpet"], detune=12, sawLevel=1, subLevel=.25, cutoff=3800, synSection=1, **env(.005, .35, .72, .16), **fenv(2.2, .005, .16, .35, .15), **dirt(.12, 3, .25), **echo(.16, 3, .3)), "A trumpet in front, and a punchy supersaw right behind it."),
("Glide Horn Lead", dict(windWho=WHO["horn"], windSlur=.95, hybHorn=.8, hybBrass=.8, **echo(.18, 3)), "Overlap the notes and both of them glide."),
("Reed Laser", dict(windWho=WHO["oboe"], windOther=OTHER["pulse"], toneMorph=.7, xyY=.8, **echo(.2, 3)), "Sharp, thin, with a real vibrato."),
("Soprano Sky Lead", PUNCH | dict(windWho=WHO["sopranosax"], xyY=.6, cutoff=5000, **room(.24, .8, 3), **echo(.2, 6, .45)), "High and open."),
])
add("Leads", "Hip-hop", "Unique", lead("trumpet"), [
("Muted Night Lead", dict(windMute=MUTE["harmon"], xyY=.75, subLevel=.6, sawLevel=.2, cutoff=1600, **echo(.16)), "Harmon mute with a sub under it."),
("Square Flute Lead", dict(windWho=WHO["flute"], windOther=OTHER["square"], toneMorph=.5, xyY=.85, windAir=.60), "A flute from a small console."),
("Bone Whistle", dict(windWho=WHO["trombone"], windOther=OTHER["soft"], toneMorph=.85, xyY=1, windSlur=.9), "Pure tone, played with a slide."),
("West Coast Clarinet", dict(windWho=WHO["clarinet"], windOther=OTHER["soft"], toneMorph=.6, xyY=.8, windSlur=.85, sawLevel=.3, cutoff=2400), "High, smooth and lazy."),
])
add("Leads", "Pop", "Unique", lead("altosax"), [
("Sax and Saw", PUNCH | dict(xyY=.6, windFrill=FRILL["scoop"], windFrills=.3), "They bend into the notes together."),
("Growl Lead", dict(windWho=WHO["tenorsax"], windFrill=FRILL["growl"], windFrills=.6, hybHorn=.8, hybBrass=1, **dirt(.25)), "Both of them growl."),
("Talking Lead", dict(windWho=WHO["trombone"], windMute=MUTE["plunger"], hybHorn=1, modEnvA=.1, modEnvD=.35, modEnvS=.2, **mods(("modenv", "mute", 1), ("wheel", "mute", .8)), xyY=.45), "Wah on both sides."),
("Falling Lead", PUNCH | dict(windWho=WHO["trumpet"], windFrill=FRILL["fall"], windFrills=.6, xyY=.5), "The synth falls off the note with the player."),
("Hollow Clarinet Lead", dict(windWho=WHO["clarinet"], sawLevel=0, subLevel=1, cutoff=3000, xyY=.6), "Square waves of two kinds."),
("Piccolo Sparks", dict(windWho=WHO["piccolo"], windOther=OTHER["glass"], toneMorph=.5, xyY=.85, **echo(.24, 3, .5)), "Small and bright, with echoes."),
])

# ==== Keys and plucks ===========================================================================================================
def key(who, **k): return both(who) | dict(windPlayers=0, hybStart=1, hybStartTime=.15, hybBreath=0, windVibrato=.2, ensMix=.25, subLevel=.4, sawLevel=.7, cutoff=1800, **fenv(1.5, .005, .5, .2), **env(.005, 1.1, .2, .5)) | ROOM | k
add("Keys & Plucks", "House", "Unique", key("flute"), [
("Breath Organ", dict(windOther=OTHER["bars"], toneMorph=1, hybStart=0, xyY=1, windVibrato=0, windAir=.57, windHuman=.2), "Drawbars that somebody blows."),
("Chiff Pluck", dict(cutoff=2600, **echo(.18, 3)), "The start of a flute on a soft pluck."),
("Clarinet Marimba", dict(windWho=WHO["clarinet"], windOther=OTHER["soft"], toneMorph=.5, sawLevel=0, subLevel=1, cutoff=1500, **env(.005, .6, 0, .4)), "Woody and short."),
("Oboe Clavinet", dict(windWho=WHO["oboe"], hybStartTime=.08, sawLevel=1, cutoff=3200, **fenv(2, .005, .2, .1), **env(.005, .8, .15, .12), windEnds=0), "Dry and nasal."),
("Brass Bells", dict(windWho=WHO["trumpet"], windOther=OTHER["glass"], toneMorph=.7, sawLevel=.2, subLevel=.7, cutoff=3000, **env(.005, 1.6, 0, 1.6), **room(.26, .8, 3)), "Struck glass with a tongue in it."),
("Bassoon Pluck", dict(windWho=WHO["bassoon"], cutoff=1200, windEnds=0, **env(.005, .5, .05, .2)), "Round and short, for low figures."),
("Horn Rhodes", dict(windWho=WHO["horn"], sawLevel=.1, subLevel=1, cutoff=1600, **env(.005, 1.8, .25, .6), **chorus(.3, 1)), "A soft horn in front of an electric piano."),
("Harp of Reeds", dict(windWho=WHO["englishhorn"], cutoff=2000, **env(.005, 1.3, 0, 1.2), **echo(.16, 2, .4)), "Arpeggios that breathe."),
])

# ==== Basses ====================================================================================================================
def bass(who, **k): return both(who) | dict(windPlayers=0, windStage=.05, sawLevel=1, subLevel=.7, detune=3, cutoff=1400, **fenv(1.4, .005, .3, .2, .2), **env(.005, .3, .9, .12), ensMix=0, hybBreath=.6, windEnds=.1) | room(.05, .3, .8) | k
add("Basses", "House", "Unique", bass("tuba"), [
("Growling Horn Bass", dict(synSection=0, xyY=.35, hybHorn=.9, hybBell=1 + WHO["trombone"], hybBrass=1, windMute=MUTE["plunger"], modEnvA=.05, modEnvD=.35, **mods(("modenv", "mute", .9)), cutoff=2600), "A bass synth and a tuba, through a trombone with a plunger."),
("Tuba and Saw", dict(windEnds=.2, windEndsThin=1, synSection=0, cutoff=1900, windBright=.65, windChamber=.3, fxEOn=1, fxE1F=230, fxE1G=4, fxE1Q=.6, fxE2F=530, fxE2G=-3.5, fxE2Q=1.1, fxDlOn=1, fxDlMix=.3, fxDlTime=3, fxDlFeed=.45, fxDlFilter=4, fxDlCut=400, fxDlRes=0), "The tuba gives the weight, the saw the line. Its echo has no lows."),
("Bari Bass", dict(synSection=0, windWho=WHO["barisax"], xyY=.6), "A baritone sax that a synth holds up."),
("Bass Clarinet Sub", dict(windWho=WHO["bassclarinet"], sawLevel=0, subLevel=1, cutoff=500, xyY=.6), "Wood on top, sine below."),
("Brass Rubber Bass", dict(windWho=WHO["tuba"], xyY=.72, windOther=OTHER["horn"], toneMorph=.5, windChamber=.6, windBright=1, windDynamics=1, windSlur=.75, windEnds=.8, windEndsThin=1, hybBreath=.8, hybHorn=.6, hybBrass=.8, resonance=.1, cutoff=1400, **fenv(1.2, .005, .22, .3, .15), **dirt(.2, 3, .3)), "A tuba and a French horn in one bell. Overlap the notes and it bounces between them."),
("Brass Edge Bass", dict(windWho=WHO["basstrombone"], hybHorn=1, hybBrass=1, xyY=.3, cutoff=5000), "Play it hard: the horn tears the wave."),
])
add("Basses", "Hip-hop", "Unique", bass("tuba"), [
("Parade 808", dict(sawLevel=0, subLevel=1, cutoff=300, hybStart=.8, hybStartTime=.25, hybBreath=0, **env(.005, 1.4, .3, .4)), "A sousaphone hits, a sub stays."),
("Dirty Bari Bass", dict(synSection=0, windWho=WHO["barisax"], windFrill=FRILL["growl"], windFrills=.5, **dirt(.3, 7, .35)), "Low and rude."),
("Round Horn Bass", dict(windWho=WHO["horn"], xyY=.55, cutoff=600, windBright=.36), "Soft shoulders."),
("Drone Bass Reeds", dict(windWho=WHO["bassclarinet"], windLungs=0, xyY=.7, windOther=OTHER["saw"], toneMorph=.4, toneLfoRate=.1, toneLfoDepth=.8, cutoff=900, ampRelease=.8), "One long note that keeps moving."),
])

# ==== Textures ==================================================================================================================
def texture(who, **k): return pad(who) | dict(granMix=.36, xyX=.85, windLungs=0) | room(.4, .95, 6.5) | k
add("Textures", "Cinematic", "Experimental", texture("winds"), [
("Woodwind Dust", dict(xyY=1, granFrom=2, granPitch=12, granSpread=1.5, grainSize=.25), "Small pieces of an orchestra, floating."),
("Trumpets in Pieces", dict(windWho=WHO["trumpets"], xyY=1, windFrill=FRILL["flutter"], granFrom=2, granPitch=-12, grainSize=.2, granDensity=3), "Flutter tongue cut into low grains."),
("Air Shaft", dict(windWho=WHO["altoflute"], xyY=1, windAir=1, windBright=.1, granPitch=-24, granFrom=2, windOther=OTHER["soft"], toneMorph=.6), "Mostly wind."),
("Growling Deep", dict(windChamber=.4, windWho=WHO["trombones"], xyY=.8, windFrill=FRILL["growl"], windFrills=.8, granPitch=-24, cutoff=500), "Something large breathes out."),
("Reed Swarm", dict(windWho=WHO["oboe"], windPlayers=1, xyY=1, windTuning=0, windHuman=1, granMix=.25, granPitch=0, windFrill=FRILL["trill"]), "Too many oboes."),
("Frozen Horns", dict(windWho=WHO["horns"], xyY=1, windOther=OTHER["glass"], toneMorph=.6, granPitch=12, windVibrato=0), "A chord that has stopped in the air."),
("Radio Brass", dict(windWho=WHO["brass"], xyY=.9, granMix=.15, **dirt(.4, 11, .5), fxEOn=1, fxELoCut=350, fxEHiCut=3200), "A broadcast from long ago."),
("Whale Tuba", dict(windWho=WHO["tuba"], xyY=.8, windSlur=1, windFrill=FRILL["scoop"], windFrills=1, granPitch=-12, **echo(.3, 7, .6)), "Slides, echoes, deep water."),
("Breathing Forest", dict(windWho=WHO["quintet"], windPlayers=.5, xyY=1, windAir=1, lfo1Rate=.11, **mods(("lfo1", "blow", .3)), granFrom=2), "It gets louder and softer by itself."),
("Vowel Storm", dict(windWho=WHO["saxes"], xyY=1, windOther=OTHER["ah"], toneMorph=.7, lfo1Shape=6, lfo1Rate=.8, **mods(("lfo1", "morph", .8), ("lfo1", "pan", .3)), granMix=.3), "Many mouths, no words."),
])

# ==== Rhythmic ==================================================================================================================
def pulse(who, steps, div=2, **k): return pad(who) | dict(hybBreath=.3, ampAttack=.01, ampRelease=.4, windEnds=.3, **gate(steps, div)) | ROOM | k
add("Rhythmic", "House", "Unique", pulse("saxes", "9..9..9.9..9..9."), [
("Tresillo Saxes", dict(xyY=.7, cutoff=2600), "Three against two, from held chords."),
("Chopped Horns", dict(windWho=WHO["pophorns"], xyY=.8, cutoff=3000) | gate("9.99.9.99.9.999."), "Hold a chord: the gate does the arranging."),
("Offbeat Brass", dict(windDynamics=.45, windWho=WHO["brass"], xyY=.65, cutoff=2400) | gate("..9...9...9...9."), "Always between the beats."),
("Pumping Clarinets", dict(windWho=WHO["clarinet"], xyY=.75, cutoff=1500) | gate("1359135913591359", 2, 1.0, 1.0, 30), "Swells on every beat."),
("Trance Trumpets", dict(windWho=WHO["trumpets"], xyY=.5, detune=11, synSection=1, cutoff=4200, **echo(.18, 3)) | gate("9.6.9.6.9.69.6.9"), "Held chords become a rhythm."),
("Triplet Reeds", dict(windWho=WHO["bassclarinet"], xyY=.7, cutoff=1400) | gate("9.6.9.6.9.6.", 4), "A slow shuffle down low."),
("Flute Morse", dict(windWho=WHO["flute"], xyY=.85, windAir=.59, **echo(.22, 3, .5)) | gate("9.9.9...99..9.."), "A message in breath."),
("Machine Room Brass", dict(windChamber=.3, windWho=WHO["trombones"], xyY=.5, hybHorn=1, hybBrass=1, cutoff=3500, **dirt(.25)) | gate("99.699.699.69.9.", 3, .8), "Pistons."),
])
add("Pads", "House", "Unique", pad("pophorns", **HALL), [
("Deep Horn Chords", dict(xyY=.65, cutoff=1100, **fenv(1.2, .02, .6, .3), **env(.02, .5, .8, .5), **echo(.16, 3)), "Minor sevenths, late at night."),
("Flute Garden", dict(windWho=WHO["flute"], xyY=.7, cutoff=2200, **chorus(.3), **echo(.16, 3)), "Green, warm and slow."),
("Saxes Through a Wall", dict(windWho=WHO["saxes"], xyY=.75, cutoff=500, windBright=.3, windStage=.8), "The party is next door."),
])
add("Hybrids", "Cinematic", "Unique", both("trombones", **HALL), [
("Braam", dict(windWho=WHO["brass"], xyY=.8, windBright=.47, windPlayers=1, windDynamics=.9, windHuman=.75, windStage=.6, windEnds=.6, hybBreath=.9, hybHorn=1, hybBrass=.2, hybBell=1 + WHO["basstrombone"], sawLevel=.35, subLevel=1, detune=5, drift=.6, ensMix=0, cutoff=700, windChamber=.5, **env(.01, 1.2, .7, 1.6), fxEOn=1, fxELoF=130, fxELoG=6, fxE2F=2400, fxE2G=-1.5, fxE2Q=.7, **room(.4, 1, 6)), "Every low brass player there is, at full strength, and the ground under them. One low key is enough."),
("Two Horns, One Real", dict(windWho=WHO["horn"], windPlayers=0, xyY=.5, hybHorn=1, hybBreath=1, hybBrass=.7, sawLevel=1, cutoff=4200, **env(.03, .3, 1, .4), ensMix=.1), "A player on one side, a machine through the same horn on the other."),
("Organ With Lungs", dict(windWho=WHO["winds"], xyY=.75, windOther=OTHER["bars"], toneMorph=.5, windVibrato=.2, cutoff=2400), "Woodwinds that lean toward an electric organ."),
])
add("Leads", "Cinematic", "Unique", lead("horn", **HALL), [
("Duel Lead", PUNCH | dict(xyY=.5, windBright=.65, hybBrass=.7, hybHorn=.7), "Horn and saw stand across from each other."),
("Alto Flute Sine", dict(windWho=WHO["altoflute"], sawLevel=0, subLevel=1, cutoff=900, xyY=.6, windAir=.59), "Air above, a pure tone below."),
])
add("Keys & Plucks", "Indie", "Unique", key("clarinet"), [
("Toy Reed Organ", dict(windOther=OTHER["bars"], toneMorph=.5, hybStart=0, xyY=1, windHuman=.8, windTuning=0, windAir=.8, orgTremulant=.3), "Small, wheezing and sweet."),
("Soft Brass Keys", dict(windWho=WHO["flugel"], cutoff=1100, **env(.005, 1.4, .35, .5), hybStartTime=.3), "A flugelhorn's start on a mellow key sound."),
])
add("Basses", "Trance", "Unique", bass("basstrombone"), [
("Rolling Reed Bass", dict(windDynamics=.7, windWho=WHO["bassclarinet"], cutoff=900, **env(.005, .16, .3, .06), windEnds=0), "Sixteenths under a kick drum."),
])

# ==== Forges: a sound and a phrase made for each other, with the Forgeruns on ====================================================
def forge(sound, **k): return sound | dict(bowOn=1) | k
add("Forgeruns", "Jazz", "Acoustic", forge(group("street", **CLUB, windStage=.2)), [
("Swing Forge", dict(windBright=.6, windDynamics=.85, windPlayers=.8, windHuman=.75, windVibrato=.6, windFrill=FRILL["feel"], windFrills=.3, windTuning=.35, windChamber=.35), "Hold one key: a big band swings a twelve-bar blues in it, with a walking bass. Best at 130 to 150 BPM."),
])
add("Forgeruns", "Folk", "Acoustic", forge(group("marching", **ROOM, windStage=.35)), [
("Parade Forge", dict(windChamber=.6, windBright=.62, windDynamics=.85, windVibrato=.55, windHuman=.7, windPlayers=.35), "Hold one key: a street parade comes around the corner, tuba and all. Best at 90 to 110 BPM."),
])
add("Forgeruns", "Cinematic", "Acoustic", forge(group("marching", **room(.21, .85, 2.7), windStage=.5)), [
("Score Forge", dict(windChamber=.6, windBright=.66, windDynamics=.9, windPlayers=.7), "Hold one key: low brass drives, the horns and trumpets carry the theme. Best at 110 to 130 BPM."),
])
add("Forgeruns", "Orchestral", "Acoustic", forge(group("marching", **room(.15, .6, 1.8), windStage=.4)), [
("March Forge", dict(windChamber=.6, windBright=.6, windDynamics=.8, windEnds=.15, windHuman=.45), "Hold one key: a military band in white gloves. Best at 110 to 120 BPM."),
])
add("Forgeruns", "Church", "Acoustic", forge(organ(**CHURCH)), [
("Fugue Forge", stops(principal8=1, octave4=.9, octave2=.7, mixture=.6, subbass=.8, trombone16=.35) | dict(orgChiff=.8, orgSpeech=.35), "Hold one key: three voices enter one after the other and argue. Best at 80 to 100 BPM."),
])
add("Forgeruns", "Orchestral", "Acoustic", forge(group("quintet", **ROOM, windStage=.45)), [
("Clockwork Forge", dict(windVibrato=.3, windHuman=.35, windEnds=.1, windBright=.54, windDynamics=.7), "Hold one key: five players turn inside each other like gears. Best at 116 to 136 BPM."),
])
add("Forgeruns", "House", "Unique", forge(both("pophorns", **STUDIO)), [
("House Forge", dict(xyY=.74, windBright=.7, windDynamics=.7, windStage=.12, hybBreath=.85, hybHorn=.7, hybBrass=.6, hybBell=1 + WHO["barisax"], sawLevel=.7, subLevel=.45, detune=7, cutoff=2400, ensMix=.15, **env(.005, .3, .8, .12), **dirt(.18, 3, .3), **echo(.1)), "Hold one key: bass, stabs and the hook, all of them blown. Best at 120 to 128 BPM."),
])
add("Forgeruns", "House", "Unique", forge(both("street", **CLUB)), [
("Polka Forge", dict(xyY=.86, windBright=.66, windDynamics=.8, windStage=.18, windHuman=.65, windTuning=.3, windChamber=.45, hybBreath=.85, hybHorn=.6, hybBrass=.4, hybBell=1 + WHO["tuba"], sawLevel=.5, subLevel=.7, detune=6, cutoff=1900, ensMix=0, **env(.005, .25, .7, .09), **dirt(.12, 3, .25)), "Hold one key: the village dance gets a kick drum. Best at 122 to 134 BPM."),
])
add("Forgeruns", "Hip-hop", "Unique", forge(group("saxquartet", **room(.17, .55, 1.9, .62), windStage=.25)), [
("Dusty Forge", dict(windVibrato=.5, windBright=.4, windDynamics=.6, windHuman=.8, windAir=.56, **dirt(.22, 11, .3), **chorus(.6, 9, .5), fxChDepth=.45, fxChNoise=.7, fxEOn=1, fxELoCut=70, fxEHiCut=5200), "Hold one key: four saxes on an old record, smoke in the room, ready for a beat. Best at 76 to 90 BPM."),
])
add("Forgeruns", "Pop", "Acoustic", forge(group("street", **ROOM, windStage=.2)), [
("Ska Forge", dict(windChamber=.5, windBright=.66, windDynamics=.8, windVibrato=.3, windHuman=.75, windTuning=.25), "Hold one key: the offbeats, the walking bass and the tune. Best at 140 to 164 BPM."),
])
add("Forgeruns", "Ambient", "Unique", forge(pad("winds", **CHURCH)), [
("Dawn Forge", dict(xyY=.72, windPlayers=.5, windDynamics=.7, windBright=.44, cutoff=1300, hybBreath=.8, windLungs=0), "Hold one key: it gets light slowly. Best at 50 to 66 BPM."),
])
add("Forgeruns", "Cinematic", "Unique", forge(both("trombones", **room(.3, .92, 4.5))), [
("Doom Forge", dict(xyY=.7, windBright=.5, windDynamics=.75, windPlayers=.7, hybBreath=.9, hybHorn=.9, hybBrass=.1, hybBell=1 + WHO["basstrombone"], sawLevel=.4, subLevel=.9, detune=5, cutoff=800, ensMix=0, **env(.01, .8, .8, .9), fxEOn=1, fxELoF=120, fxELoG=2.5), "Hold one key: hammers, and somebody singing over them. Best at 56 to 76 BPM."),
])
add("Forgeruns", "Trance", "Unique", forge(both("marching", **room(.24, .85, 3.4))), [
("Trance Forge", dict(xyY=.56, windPlayers=.5, windBright=.46, windDynamics=.75, windStage=.4, windHuman=.6, windChamber=.4, hybBreath=.6, hybHorn=.5, hybBrass=.25, hybBell=1 + WHO["trombone"], sawLevel=1, subLevel=.6, detune=12, cutoff=1100, synSection=1, ensMix=.35, **env(.02, .6, .9, .6), **echo(.12, 3, .35)), "Hold one key: low brass pads carry the sunrise, and the melody stays down there with them. Best at 130 to 140 BPM."),
])
add("Forgeruns", "Drum & Bass", "Unique", forge(both("street", **ROOM)), [
("Jungle Forge", dict(xyY=.78, windBright=.64, windDynamics=.8, windStage=.2, windHuman=.4, windTuning=.25, windChamber=.5, hybBreath=.7, hybHorn=.8, hybBrass=.4, hybBell=1 + WHO["tuba"], sawLevel=.3, subLevel=1, detune=5, cutoff=700, ensMix=0, **env(.005, .4, .85, .12), **echo(.2, 3, .45)), "Hold one key: dub bass, horn stabs and a tune over the top. Put a breakbeat under it. Best at 160 to 172 BPM."),
])
add("Forgeruns", "Drum & Bass", "Unique", forge(both("quintet", **HALL)), [
("Liquid Forge", dict(xyY=.6, windBright=.5, windDynamics=.7, windStage=.3, windHuman=.65, windVibrato=.55, hybBreath=.5, sawLevel=.5, subLevel=.9, detune=9, cutoff=1200, synSection=1, ensMix=.45, **env(.03, .5, .85, .5), **echo(.16, 3, .4)), "Hold one key: soft reeds, a flute in the rain and a deep bass. Best at 168 to 176 BPM."),
])

# ==== Cinematic hits ============================================================================================================
# One key is a hit: the chord it plays (Hits.h), whether it ends by itself (Attack and Decay say when), and how long the hall rings.
CHORD = {n: i for i, n in enumerate("one octaves fifth minor major cluster".split())}
def hit(chord="one", tail=.45, last=.2, ends=.3): return dict(hitChord=CHORD[chord], hitTail=tail, hitOneShot=1, **env(.01, last, 1, ends))
def goes_on(chord="one", tail=.5, ends=.35): return dict(hitChord=CHORD[chord], hitTail=tail, **env(.01, .3, 1, ends))
def all_play(way): return {f"windLane{i}": LANE[way] for i in range(1, 17)}
def drops(back, deep=-.5, struck=.3): return dict(modEnvA=struck, modEnvD=back, modEnvS=0, modEnvR=.4, modCurveA=-.7, modCurveD=-.5, **mods(("modenv", "blow", deep)))      # struck, at once soft, and back up after so many seconds
def grows(over, deep=-.7): return drops(over, deep, .001)               # soft from the first moment, and up to full force
LOUD = dict(windDynamics=.9, windBright=.74, windPlayers=.75, windStage=.45, windHuman=.45, windEnds=.1, windOverlap=0)

add("Cinematic Hits", "Cinematic", "Acoustic", group("brass", **LOUD), [
("Brass Hit in Octaves", all_play("accented") | hit("octaves"), "One key, tuba to trumpets in octaves, struck once."),
("Brass Hit in Minor", all_play("accented") | hit("minor", .5), "A whole minor chord on one key. Each note goes to the players who would have it."),
("Brass Hit in Major", all_play("accented") | hit("major", .45), "The bright one, for a logo or a victory."),
("Brass Hammer", all_play("accented") | hit("fifth", .5, .34) | dict(windPlayers=.9, windBright=.8), "An open fifth, wide and very hard."),
("Tight Brass Jab", all_play("staccato") | hit("octaves", .18, .1, .1) | dict(windStage=.2), "Short and close, for a fast cut."),
("Brass Cluster Jab", all_play("staccato") | hit("cluster", .5, .14, .2) | dict(windBright=.8), "Neighboring notes all at once. Something is behind the door."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", group("trombones", **LOUD), [
("Low Brass Blow", all_play("accented") | hit("fifth", .55, .4) | dict(windChamber=.5), "Trombones and basses, one heavy blow. Play it low."),
("Trombone Growl Hit", hit("octaves", .45, .45) | dict(windFrill=FRILL["growl"], windFrills=.4, windBright=.7), "Low brass with a tear in it."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", group("horns", **LOUD), [
("Horns Bells Up Hit", all_play("accented") | hit("fifth", .55, .3), "Horns with the bells in the air."),
("Stopped Horn Sting", all_play("accented") | hit("cluster", .4, .25) | dict(windMute=MUTE["stopped"]), "A hand in the bell: metal and spite."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", group("trumpets", **LOUD), [
("Trumpet Alarm Hit", all_play("staccato") | hit("major", .4, .16) | dict(windBright=.8), "High, bright and gone. Play it high."),
("Muted Trumpet Sting", all_play("accented") | hit("cluster", .38, .2) | dict(windMute=MUTE["straight"]), "Needles, for a fright."),
])

add("Cinematic Hits", "Cinematic", "Morphing", group("brass", **LOUD), [
("Brass Strike and Swell", all_play("accented") | goes_on("minor") | drops(1.8), "Struck, at once soft, and back up. The top comes two seconds after the key."),
("Brass Strike and Hold", all_play("accented") | goes_on("fifth"), "A hard start that stays for as long as the key is down."),
("Brass Rise", goes_on("minor", .5, .12) | grows(2.4), "From almost nothing to everybody in two and a half seconds. Let go for the cut."),
("Brass Rise in Fifths", goes_on("fifth", .55, .12) | grows(4.0), "A longer climb: four seconds to the top."),
("Brass Hit and Fall", goes_on("octaves", .45) | dict(windFrill=FRILL["fall"], windFrills=.8), "Everybody slides off the note when the key comes up."),
("Fluttering Cluster", goes_on("cluster", .5) | dict(windFrill=FRILL["flutter"], windFrills=.9, windBright=.8), "Flutter tongue on neighboring notes, held. Panic."),
])
add("Cinematic Hits", "Cinematic", "Morphing", group("horns", **LOUD), [
("Horn Rip", goes_on("octaves", .5) | dict(windFrill=FRILL["scoop"], windFrills=.02, windBright=.8), "The horns lean into the note from just below, and hold it."),
])
add("Cinematic Hits", "Cinematic", "Morphing", group("trombones", **LOUD), [
("Trombones Slide Away", goes_on("cluster", .55) | dict(windFrill=FRILL["fall"], windFrills=1, windBright=.8), "A low cluster that sinks into the floor when you let go."),
])

add("Cinematic Hits", "Cinematic", "Acoustic", group("winds", **LOUD), [
("Woodwind Hit", all_play("staccato") | hit("minor", .4, .14), "Flutes to bassoons, short and together."),
("Woodwind Shriek", all_play("accented") | hit("cluster", .5, .4) | dict(windBright=.6, windHuman=.8, windVibrato=.75, windVibDelay=.05, windPlayers=1), "High winds in a cluster, all of them at the top of their lungs. Play it high."),
("Woodwind Trill Hit", goes_on("fifth", .45) | dict(windFrill=FRILL["trill"], windFrills=.8, windBright=.7), "Struck and trilled for as long as the key is down."),
("Woodwind Flick", all_play("staccato") | hit("octaves", .3, .08, .1) | dict(windStage=.3), "A light one: a raised eyebrow."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", group("saxes", **LOUD), [
("Growling Sax Hit", hit("minor", .3, .3) | dict(windFrill=FRILL["growl"], windFrills=.7, windStage=.25), "Five saxes and a bad mood."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", solo("bassclarinet", **LOUD) | dict(windPlayers=.8), [
("Low Reed Thud", all_play("accented") | hit("octaves", .45, .22) | dict(windChamber=.5), "Bass clarinets, dark and round. Play it low."),
])

add("Cinematic Hits", "Cinematic", "Acoustic", organ(windStage=.8), [
("Organ Hit in Minor", hit("minor", .7, .35, .2) | stops(bourdon16=.7, principal8=1, octave4=1, quint=.6, octave2=.9, mixture=1, trumpet8=.9, subbass=1, trombone16=.9) | dict(orgChiff=.8, orgSpeech=.12), "Full organ, one chord, and the church answers."),
("Organ Cluster", hit("cluster", .7, .5, .2) | stops(bourdon16=.8, principal8=1, octave4=1, octave2=.8, mixture=1, trumpet8=1, subbass=1, trombone16=1, open32=.6) | dict(orgChiff=.7, orgSpeech=.12), "Both arms on the keys."),
("Organ Pedal Blow", hit("octaves", .6, .6, .2) | stops(bourdon16=1, subbass=1, open32=1, trombone16=1, principal8=.6) | dict(orgSpeech=.1, orgChiff=.6), "The large pipes alone. The floor feels it. Play it low."),
("Organ Dread", goes_on("fifth", .7, .2) | stops(bourdon16=1, gamba8=.7, quint=.6, trumpet8=.7, subbass=1, trombone16=.8) | dict(orgMistuned=.8, orgTremulant=.3, orgTremRate=6), "Stays for as long as you hold it, a little out of tune."),
])

# ---- The full orchestra on one key (Orchestra.h): brass in front, and behind it woodwinds, strings, timpani, bass drum and cymbals ----
def orchestra(woods=.6, strings=.7, timpani=.7, drum=.65, cymbals=.62, length=.35, lead=0, **more): return dict(orcWoods=woods, orcStrings=strings, orcTimpani=timpani, orcDrum=drum, orcCymbals=cymbals, orcLength=length, orcLead=lead) | {"orc" + k[0].upper() + k[1:]: v for k, v in more.items()}
def wide(weight=.75, top=.85, left=.6): return dict(weight=weight, top=top, left=left)          # (the user's notes of round 3: body in the lows, strings and woodwinds over the brass, the strings to the left)
def gives(deep=-.35, over=.4): return dict(modEnvA=over, modEnvD=.1, modEnvS=1, modEnvR=.4, modCurveA=.4, **mods(("modenv", "blow", deep)))          # struck, and then the players give way as people do: a chord that stands still is an organ
def edge(saw=.7, sub=.6, much=.62, cutoff=1500): return dict(xyY=much, sawLevel=saw, subLevel=sub, detune=9, ensMix=.3, cutoff=cutoff, **fenv(1.6, .005, .35, .25))
def swells_to(lead, last=.35, deep=-.72, ends=.3): return grows(lead, deep) | dict(modCurveD=-.85, orcLead=lead) | env(.01, lead + last, 1, ends)          # the brass climbs while cymbals and timpani roll, and everybody arrives together

add("Cinematic Hits", "Orchestral", "Acoustic", group("brass", **LOUD), [
("Full Orchestra in Minor", all_play("accented") | hit("minor", .6, .8, .5) | orchestra(woods=.68, strings=1, timpani=.72, drum=.66, cymbals=.36, length=.8, **wide(.9, 1, .75), players=.5, held=1, high=.8) | gives(-.18) | dict(windBright=.6, windHuman=.7), "Everybody on one key: trumpets and horns, woodwinds, strings, timpani, bass drum and cymbals."),
("Full Orchestra in Major", all_play("accented") | hit("major", .58, .5, .45) | orchestra(woods=.7, strings=.8, timpani=.76, drum=.78, cymbals=.68, length=.52, **wide(.9)) | dict(windBright=.7), "The same hall on its best day."),
("Orchestra in Octaves", all_play("accented") | hit("octaves", .52, .36) | orchestra(woods=.72, strings=.86, drum=.7, length=.42, **wide(.9, 1, .65)) | dict(windBright=.62), "One note from the basses to the piccolo. Fits any chord under it."),
("Short Tutti", all_play("staccato") | hit("major", .3, .1, .1) | orchestra(woods=.65, timpani=.68, drum=.4, cymbals=0, length=.12) | dict(windStage=.35), "Dry and quick, for the steps before the last chord."),
("Final Chord", all_play("accented") | hit("major", .7, 1.1, .5) | orchestra(woods=.72, strings=.84, timpani=.75, drum=.7, cymbals=.68, length=.85, **wide(.85, 1)) | dict(windBright=.62), "The end of a symphony. Leave room after it."),
])
add("Cinematic Hits", "Cinematic", "Unique", group("brass", **LOUD), [
("Trailer Tutti", all_play("accented") | hit("octaves", .6, .42) | orchestra(woods=.74, strings=.88, timpani=.78, drum=.85, cymbals=.65, length=.52, **wide(.8, 1, .65)) | edge(.42, .85, .7, 900) | dict(windBright=.62), "The orchestra with a synth bass under its feet."),
("Title Card", all_play("accented") | hit("fifth", .7, .6, .5) | orchestra(woods=.5, timpani=.8, drum=.9, cymbals=.72, length=.7) | edge(.8, .8, .62, 1000), "One blow, a black screen, the name of the film. Play it low."),
("Steel Orchestra", all_play("accented") | hit("minor", .5, .32) | orchestra(woods=.7, strings=.88, drum=.8, cymbals=.75, length=.45, **wide(.8, 1, .65)) | edge(.95, .5, .6, 2300) | dict(windBright=.62) | dirt(.22, 2, .3), "Saws among the violins: a hit with a metal rim."),
("Machine War Tutti", all_play("staccato") | hit("fifth", .35, .16, .12) | orchestra(woods=.4, strings=.8, timpani=.75, drum=.85, cymbals=.45, length=.2) | edge(.8, .7, .6, 1700) | dirt(.25, 0, .5), "Short enough to repeat on every beat."),
])
add("Cinematic Hits", "Cinematic", "Acoustic", group("brass", **LOUD), [
("Black Orchestra", all_play("accented") | hit("cluster", .65, .45, .4) | orchestra(woods=.65, strings=.78, timpani=.75, drum=.8, cymbals=.6, length=.5, weight=.6, top=0, left=.85) | dict(windBright=.8), "Every neighbor of the note, all at once."),
("Under the Mountain", all_play("accented") | hit("fifth", .75, .6, .4) | orchestra(woods=.5, strings=.88, timpani=.8, drum=.92, cymbals=0, length=.72, **wide(.85, .5, .9)) | dict(windChamber=.6, windBright=.62, windStage=.6), "No cymbals, no light. Play it low."),
("Orchestra in Fright", all_play("staccato") | hit("cluster", .5, .16, .2) | orchestra(woods=.75, strings=.85, timpani=.55, drum=.5, cymbals=.55, length=.2) | dict(windBright=.84), "High and close together. Somebody was standing behind you."),
])
add("Cinematic Hits", "Pop", "Unique", group("brass", **LOUD), [
("Sampler Orchestra 1984", all_play("staccato") | hit("minor", .16, .3, .12) | orchestra(woods=.6, strings=.8, timpani=.72, drum=.6, cymbals=.6, length=.4) | dict(windStage=.8, windHuman=.2) | dirt(.85, 11, .42), "The orchestra that fit into one key of a very expensive machine: small, grainy, on every record. Rebuilt, no sample."),
("Rave Orchestra 1991", all_play("staccato") | hit("minor", 0, .22, .08) | orchestra(woods=.7, strings=.8, timpani=.6, drum=.6, cymbals=.55, length=.18) | dict(windStage=.45, windHuman=.1, windBright=.84) | dirt(.62, 10, .42) | echo(.07, 3, .18) | dict(fxDlTone=.3) | room(.1, .35, .8, .7), "The same trick ten years on: harder, brighter, over a breakbeat."),
])
add("Cinematic Hits", "Cinematic", "Morphing", group("brass", **LOUD), [
("Roll into the Hit", hit("minor", .55) | orchestra(timpani=.75, drum=.75, cymbals=.75, length=.45) | swells_to(1.6), "Cymbals and timpani roll, the brass climbs, and everybody strikes 1.6 seconds after the key. Tap it that long before the beat."),
("Long Road to the Hit", all_play("accented") | hit("fifth", .65) | orchestra(woods=.48, strings=.94, timpani=.74, drum=.78, cymbals=.45, length=.85, **wide(.85, 1, .85), players=.42, tremble=.81, onBeat=1, held=1, high=.52) | swells_to(3.2, .7, -.85, .6), "Violins tremble, flutes and brass climb, and everybody strikes on a beat of the song: about three seconds after the key, two bars at 150, one at 75."),
])
