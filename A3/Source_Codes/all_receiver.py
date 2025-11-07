# receiver.py - The receiver in the reliable data transfer protocol
import sys
from SW.sw_receiver import sw_receiver
from GBN.gbn_receiver import gbn_receiver


if __name__ == '__main__':
    protocol = sys.argv[1]
    window_size = int(sys.argv[2])
    rto = float(sys.argv[3])

    if(protocol == "GBN"):
        gbn_receiver_obj = gbn_receiver(25600,"gbn_loco.jpg")
        download_time = gbn_receiver_obj.gbn_run()
        with open('download_time_gbn.txt', 'a') as f1:
            f1.write(str(download_time)+"\n")

    elif(protocol == "SW"):
        sw_receiver_obj = sw_receiver(25600,"sw_loco.jpg")
        download_time = sw_receiver_obj.gbn_run()
        with open('download_time_sw.txt', 'a') as f1:
            f1.write(str(download_time)+"\n")





    
   
    
#self,filename,sender_ip,sender_port,receiver_ip,receiver_port,sequence_number_bits,window_size,total_packets,timeout,www
#sr_receiver.py -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m 4 -w 8 &
    