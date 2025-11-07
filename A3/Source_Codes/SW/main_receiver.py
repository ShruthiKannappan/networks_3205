# sender.py - The sender in the reliable data transfer protocol
import packet
import socket
import sys
import _thread
import time

from packet_generator import packet_gen
from timer import Timer

from Source_Codes.SW.sw_receiver import sw_receiver

if __name__ == '__main__':
    filename = sys.argv[1]
    packet_size = int(sys.argv[2])
    window_size = float(sys.argv[3])
    
    
    gbn_receiver_obj = sw_receiver(packet_size*1024,"gbn_"+filename)
    download_time = gbn_receiver_obj.gbn_run()
    with open('download_time_gbn.txt', 'a') as f1:
        f1.write(str(download_time)+"\n")
    
    # sw_receiver_obj = gbn_receiver(packet_size*1024,"sw_"+filename)
    # download_time = sw_receiver_obj.gbn_run()
    # with open('download_time_sw.txt', 'a') as f2:
    #     f2.write(str(download_time)+"\n")
    
    
        
    


