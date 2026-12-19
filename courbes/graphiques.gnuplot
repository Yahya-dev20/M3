set encoding utf8
set datafile separator ","
set datafile columnheaders
set terminal pngcairo size 1800,670 font "Arial,19"
set border 3 lc rgb "#52647b"
set tics nomirror out
set grid ytics lc rgb "#d8e2e9"
set style line 1 lc rgb "#15528c" lw 4 pt 7 ps 1.5
set style line 2 lc rgb "#d95827" lw 4 pt 6 ps 1.6
set style line 3 lc rgb "#008172" lw 4 pt 9 ps 1.7
modeles = "M/M/1 M/M/c M/M/1/K"
titre(i) = (i==1 ? "M/M/1" : i==2 ? "M/M/c  (c = 3)" : "M/M/1/K  (K = 8)")
set key top left samplen 2
set xlabel "Charge offerte par serveur"
set yrange [0:*]
do for [j=0:1] {
    set output (j==0 ? "courbes/population.png" : "courbes/sejour.png")
    set multiplot layout 1,3 margins 0.08,0.985,0.18,0.89 spacing 0.085,0.0
    do for [i=1:3] {
        set title titre(i)
        set ylabel (j==0 ? "E[X]  (clients)" : "E[S]  (s)")
        set xrange [0:(i==3 ? 1.65 : 1)]
        set xtics 0.2
        plot "resultats/comparaison.csv" using (strcol(1) eq word(modeles,i) ? $8 : 1/0):(column(13+3*j)) with lines ls 1 title "Théorie", \
             "" using (strcol(1) eq word(modeles,i) ? $8 : 1/0):(column(14+3*j)) with points ls 2 title "Simulation"
    }
    unset multiplot
    unset output
}
set terminal pngcairo size 1800,1100 font "Arial,19"
set output "courbes/convergence.png"
set multiplot layout 2,3 margins 0.065,0.97,0.11,0.93 spacing 0.085,0.19
set logscale xy
set xrange [850:1200000]
set autoscale y
set xtics ("1 k" 1000, "10 k" 10000, "100 k" 100000, "1 M" 1000000)
set format y "10^{%T}"
set xlabel "Arrivées N"
unset ylabel
unset key
do for [j=0:4] {
    set title word("Population Séjour Attente Blocage Utilisation",j+1)." ".word(" (clients) (s) (s) (PB) (fraction)",j+1)
    plot for [i=(j==3 ? 3 : 1):3] "resultats/convergence.csv" using (strcol(1) eq word(modeles,i) ? $6 : 1/0):(column(15+3*j)) with linespoints ls i
}
unset logscale
unset border
unset tics
unset grid
unset xlabel
set title "Écarts absolus"
set key center center spacing 2
set xrange [0:1]
set yrange [0:1]
plot for [i=1:3] 2 with linespoints ls i title titre(i)
unset multiplot
unset output
