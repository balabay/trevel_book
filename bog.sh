#!/bin/bash
###############################################################################
# This script generates a bog
#
# Script requires 'xmlto' package installed with dependencies (like fop,
# xsltproc and Docbook xsl)
#
# ${1} - output directory
###############################################################################

# mkdir -p ${1}/html-single
mkdir -p ${1}/html

# generate single-page html
# xmlto xhtml-nochunks --skip-validation -o ${1}/html-single -m html_config.xsl bog.xml
# cp html.css ${1}/html-single

# generate multi-page html
xmlto xhtml --skip-validation -o ${1}/html -m html_chunk_config.xsl bog.xml
cp html.css ${1}/html

