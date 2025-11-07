# CN_A3
* Third Assignment of Computer Networks Semester 6 - Emulation of Stop and Wait, Go Back N and Selective Repeat protocols
* Analysis is done on loopback address

## Files Description
* All the protocols coded in Source_Codes folder
* Download times in matrix form are in Download_times folder (Script was written to convert serial to matrix form)
* An Index file for "(loss,latency)" location is in Download_Times/Index.txt  
* Code for generation heatmap is in HeatMap.ipynb
* Analysis done in Report.pdf
* In source code, all_sender.py and all_receiver.py contains protocols for SW,GBN (refer emul.sh)
* SR is scripted separately owing to its version incompatibility with other protocols
* Command Line arguments requirements have been fulfilled

## Usage
* To enable simulation, go to Source_Codes and run emul.sh
* Times will be written to respective files
* NOTE: One may need to add loco.jpg in Source_Codes/GBN,Source_Codes/SW in case of file open errors

## Unit Usage
* cd Source_Codes
* For Running GBN+SW:
* ```python3 all_receiver.py GBN [Window_Size] [RTO] ```
* ```python3 all_sender.py GBN [Window_Size] [RTO] ```
* (Replace "GBN" with "SW" for SW protocol)
* For Running SR with given parameters:
* ``` python2.7 ServerApp.py -f "loco.jpg" -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m [Seq_Bits] -w [Winodw_Size]```
* ``` python2.7 ClientApp.py -f "loco.jpg" -a "127.0.0.1" -b 9081 -x "127.0.0.1" -y 9080 -m [Seq_Bits] -w [Window_Size] -s [Max_Segment_Size] -n "ALL" -t [RTO] ```
* Bash file runs these commands with parameters: (W=8,RTO=0.2s,PKTSIZE=25600)
* Bash file approriately restricts the network with network parameter values we thought would demonstrate the trade-off.

## Authors 
* **Kumaresan** (CS21B045)
* **Shruthi**   (CS21B077)

## References
* Github repos mentioned in description
* Class Slides for reliability protocols
* GPT for heatmap syntax
* Google for netem manpage and tutorials and running examples

