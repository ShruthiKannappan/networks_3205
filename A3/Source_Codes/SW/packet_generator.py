from GBN.timer import Timer

class packet_gen:
    def __init__ (self,filename,packet_size):
        self.filename = filename
        self.packet_size = packet_size
        
    def make(self,seq_num, data = b''):
        seq_bytes = seq_num.to_bytes(4, byteorder = 'little', signed = True)
        return seq_bytes + data

    # Creates an empty packet
    def make_empty(self):
        return b''

    # Extracts sequence number and data from a non-empty packet
    def extract(self,packet):
        seq_num = int.from_bytes(packet[0:4], byteorder = 'little', signed = True)
        return seq_num, packet[4:]


    def generate_packets(self):
        try:
            file = open(self.filename, 'rb')
        except IOError:
            print('Unable to open', self.filename)
            return
        
        packets = []
        seq_num = 0
        while True:
            data = file.read(self.packet_size)
            if not data:
                break
            packets.append(self.make(seq_num, data))
            seq_num += 1
        file.close()    
        return packets
    