all:
	pdflatex -interaction=nonstopmode main.tex | tail
	biber main > /dev/null
	pdflatex -interaction=nonstopmode main.tex | tail


talk:
	pdflatex -interaction=nonstopmode talk.tex | tail
	# biber talk.tex > /dev/null
	pdflatex -interaction=nonstopmode talk.tex | tail


clean:
	rm *.log
	rm *.aux
	rm *.out
