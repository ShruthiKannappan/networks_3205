# Define the range of values for the nested loop
sudo fuser -k 8080/udp
i=0
for latency in "50" "100" "150" "200" "250" "500"; do
    j=0
    for loss in "0.1" "0.5" "1" "1.5" "2" "5"; do

        # Rese
        sudo tc qdisc del dev lo root 
        # Bandwidth
        sudo tc qdisc add dev lo root tbf rate 100kbit burst 1600 limit 3000
        # Loss
        sudo tc qdisc change dev lo root netem loss "$loss"%
        # Latency
        sudo tc qdisc change dev lo root netem delay "$latency"ms 10ms distribution normal
        # Run Code in 2 terminals
        python3 main_receiver.py "$loss$""_""$latency"out.jpg 25 8 &
        pid1=$!
        python3 main_server.py loco.jpg 25 8 0.2 &
        pid2=$! 

        wait $pid1 $pid2
        sleep 5
        sudo fuser -k 8080/udp
        echo "loss->$loss""latency->$latency" >>tracker.txt
    done
done
