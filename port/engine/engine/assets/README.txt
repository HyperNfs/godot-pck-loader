Shell-only PNG assets reused from the earlier OSAB00001 native test package,
which the user's console accepted. These are not replacement game assets.
icon0.png: 512x512. save_data.png: 228x128.
The packaging helper checks their headers/dimensions and the resulting package
metadata entries so a diagnostic cannot silently ship without them again.
