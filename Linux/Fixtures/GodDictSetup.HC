// VMware probes run before the desktop creates the dictionary and RAM disk.
U8 *dict_file=NULL;
if (!ac.hash_table)
  ac.hash_table=HashTableNew(2048,adam_task);
if (!acd.word_lst)
  ACDWordsLoad;
CBlkDev *dict_bd=BlkDevNextFreeSlot('B',BDT_RAM);
dict_bd->max_blk=511;
dict_bd->RAM_dsk=CAlloc(512*BLK_SIZE);
BlkDevAdd(dict_bd,,FALSE,TRUE);
