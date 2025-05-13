#clear

rm psion-eo-xr
echo "Compiling..."

# https://stackoverflow.com/questions/14492436/g-optimization-beyond-o3-ofast
# https://gcc.gnu.org/onlinedocs/gcc-4.6.2/gcc/Optimize-Options.html
# https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
# https://linux.die.net/man/1/g++
# https://www.rapidtables.com/code/linux/gcc/gcc-o.html

# -march=native -frename-registers -funroll-loops
g++ -Ofast -m64 -g -o psion-eo-xr main.cpp ONoC-Structure.cpp ONoC-Solution.cpp ONoC-Optimizer.cpp ONoC-XML.cpp ONoC-SVG.cpp ONoC-Other.cpp libs/tinyxml2.cpp -D TUM -lpthread -lm -std=gnu++17

# NOTE: TURN ON LTO: https://gcc.gnu.org/wiki/LinkTimeOptimization

echo "Running..."

cp /dev/null log.txt
echo "LOG OF TEST STARTED AT $(date)" >> log.txt
./psion-eo-xr |& tee -a log.txt
