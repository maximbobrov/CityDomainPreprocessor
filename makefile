OBJ = main.o globals.o domain_mesh.o file_io.o render.o
FLAG = -O2
LIBS = -lpng -lglut -lGL -lGLU
CXX = g++

CityDomainPreprocessor.bin : $(OBJ)
	$(CXX) -o CityDomainPreprocessor.bin $(OBJ) $(LIBS)

main.o : main.cpp globals.h domain_mesh.h file_io.h render.h
	$(CXX) -c $(FLAG) main.cpp

globals.o : globals.cpp globals.h
	$(CXX) -c $(FLAG) globals.cpp

domain_mesh.o : domain_mesh.cpp domain_mesh.h globals.h
	$(CXX) -c $(FLAG) domain_mesh.cpp

file_io.o : file_io.cpp file_io.h globals.h
	$(CXX) -c $(FLAG) file_io.cpp

render.o : render.cpp render.h globals.h domain_mesh.h
	$(CXX) -c $(FLAG) render.cpp

clean :
	rm -f CityDomainPreprocessor.bin $(OBJ)
