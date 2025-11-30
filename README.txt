Photos and scripts for their processing.

To take frame from video the kdenlive application is used.
To resize pictures for HTML: 

find -name "*.jpg" -exec mogrify -resize 1024X768 {} \;

To check spelling:

hunspell -d ru_RU -X -p dict.txt -l bog.xml


