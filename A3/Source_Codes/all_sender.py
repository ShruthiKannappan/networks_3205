# sender.py - The sender in the reliable data transfer protocol
import sys
from SW.sw_sender import sw_sender
from GBN.gbn_sender import gbn_sender

if __name__ == '__main__':
    protocol = sys.argv[1]
    window_size = int(sys.argv[2])
    rto = float(sys.argv[3])
    
    if(protocol == "GBN"):
        gbn_sender_obj = gbn_sender("loco.jpg",25600,window_size,0.2)
        download_time = gbn_sender_obj.gbn_run()

    elif(protocol == "SW"):
        sw_sender_obj = sw_sender("loco.jpg",25600,0.2)
        download_time = sw_sender_obj.gbn_run()

    
    
        