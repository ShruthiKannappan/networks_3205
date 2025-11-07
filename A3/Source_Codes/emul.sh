sudo fuser -k 8080/udp
sudo fuser -k 8081/udp

for latency in "50" "100" "150" "200" "250" "500"; do
    for loss in "0.1" "0.5" "1" "1.5" "2" "5"; do

        # Rese
        sudo tc qdisc del dev lo root 
        # Bandwidth
        sudo tc qdisc add dev lo root tbf rate 100kbit burst 1600 limit 3000
        # Loss
        sudo tc qdisc change dev lo root netem loss "$loss"%
        # Latency
        sudo tc qdisc change dev lo root netem delay "$latency"ms 10ms distribution normal
        # Run Code 
        python3 all_receiver.py GBN 8 0.2 &
        pid1=$!
        python3 all_sender.py GBN 8 0.2 &
        pid2=$! 

        wait $pid1 $pid2
        sleep 5
        sudo fuser -k 8080/udp
        sudo fuser -k 8081/udp
        echo "loss->$loss""latency->$latency" >>GBN_tracker.txt
    done
done

for latency in "50" "100" "150" "200" "250" "500"; do
    for loss in "0.1" "0.5" "1" "1.5" "2" "5"; do

        # Rese
        sudo tc qdisc del dev lo root 
        # Bandwidth
        sudo tc qdisc add dev lo root tbf rate 100kbit burst 1600 limit 3000
        # Loss
        sudo tc qdisc change dev lo root netem loss "$loss"%
        # Latency
        sudo tc qdisc change dev lo root netem delay "$latency"ms 10ms distribution normal
        # Run Code 
        python3 all_receiver.py SW 8 0.2 &
        pid1=$!
        python3 all_sender.py SW 8 0.2 &
        pid2=$! 

        wait $pid1 $pid2
        sleep 5
        sudo fuser -k 8080/udp
        sudo fuser -k 8081/udp
        echo "loss->$loss""latency->$latency" >>SW_tracker.txt
    done
done
cd SR

for latency in "50" "100" "150" "200" "250" "500"; do
    for loss in "0.1" "0.5" "1" "1.5" "2" "5"; do

        # Rese
        sudo tc qdisc del dev lo root 
        # Bandwidth
        sudo tc qdisc add dev lo root tbf rate 100kbit burst 1600 limit 3000
        # Loss
        sudo tc qdisc change dev lo root netem loss "$loss"%
        # Latency
        sudo tc qdisc change dev lo root netem delay "$latency"ms 10ms distribution normal
        # Run Code 
        python2.7 ServerApp.py -f "loco.jpg" -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m 4 -w 8 &
        pid1=$!
        python2.7 ClientApp.py -f "loco.jpg" -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m 4 -w 8 -s 25600 -n "ALL" -t 0.2 &
        pid2=$! 

        wait $pid1 $pid2
        sleep 5
        sudo fuser -k 9080/udp
        sudo fuser -k 9081/udp
        echo "loss->$loss""latency->$latency" >>../SR_tracker.txt
    done
done

cd ..
echo "Script_Done"
