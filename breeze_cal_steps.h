#ifndef BREEZE_CAL_STEPS_H
#define BREEZE_CAL_STEPS_H
// Standards are displayed in menu order, but the mask is indexed by CAL_*.
static inline unsigned cal_next_index(const menuitem_t *steps,unsigned mask,unsigned n) {
  unsigned i=0;
  while(i<n && (mask&(1u<<steps[i].data)))++i;
  return i;
}
// Reuse band tile states 1/2. Index n is Done, including the shorter LC menu.
static inline unsigned cal_tile_state(const menuitem_t *steps,unsigned mask,unsigned n,unsigned i) {
  if(i==cal_next_index(steps,mask,n))return 3;
  if(i>=n)return 0;
  return mask&(1u<<steps[i].data)?2:1;
}
#endif
