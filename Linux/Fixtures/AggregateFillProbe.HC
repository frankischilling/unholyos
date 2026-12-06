class AggBaseFill {U16 base;};
class AggLeafFill:AggBaseFill {U8 leaf;};
AggLeafFill agg_leaf={7};
agg_leaf.base*256+agg_leaf.leaf;
