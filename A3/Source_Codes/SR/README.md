# SELECTIVE REPEAT PROTOCOL


## DESCRIPTION
This is an implementation of Selective Repeat reliable transport layer protocol.


## RUNNING SERVER
python ServerApp.py -a [sender_ip] -b [sender_port] -x [receiver_ip] -y [receiver_port] -m [sequence_number_bits] -w [window_size]

e.g. python2.7 ServerApp.py -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m 4 -w 8


## RUNNING CLIENT
python ClientApp.py -f [filename] -a [sender_ip] -b [sender_port] -x [receiver_ip] -y [receiver_port] -m [sequence_number_bits] -w [window_size] -s [max_segment_size] -n [total_packets] -t [timeout]

e.g. python2.7 ClientApp.py -f "A2-1.pdf" -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m 4 -w 8 -s 1500 -n "ALL" -t 10


## Maintainer
 - Name:        Chetan Borse
 - EMail ID:    chetanborse2106@gmail.com
 - LinkedIn:    https://www.linkedin.com/in/chetanrborse
