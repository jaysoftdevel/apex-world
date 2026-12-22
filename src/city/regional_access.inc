    const std::array additionalAccess{
        Slip{"Eastbrook Exit",1550u,{2782.81f,0,2070.10f},1640.f,-1.f,false,60u,3u},
        Slip{"M3 - Eastbrook",1550u,{2841.64f,0,2029.92f},1942.f,-1.f,true,60u,3u},
        Slip{"Moorberry Lane Exit",1441u,{-2837.26f,0,-4190.06f},4150.f,-1.f,false,61u,4u},
        Slip{"M4 - Moorberry Lane",1441u,{-2887.15f,0,-4139.71f},4820.f,-1.f,true,61u,4u},
        Slip{"Fern Hill Exit",1301u,{-2172.51f,0,2987.76f},1940.f,-1.f,false,62u,5u},
        Slip{"M5 - Fern Hill",1301u,{-2253.24f,0,2975.20f},2550.f,-1.f,true,62u,5u},
        Slip{"Granary Lane Exit",1605u,{3091.58f,0,-2660.75f},2620.f,1.f,false,63u,6u},
        Slip{"M6 - Granary Lane",1605u,{3108.26f,0,-2589.87f},1990.f,1.f,true,63u,6u},
        Slip{"Bracken Way Exit",1186u,{-3828.30f,0,-172.51f},1460.f,-1.f,false,64u,56u},
        Slip{"East Heights North - Bracken Way",1186u,{-3782.10f,0,-82.78f},2080.f,-1.f,true,64u,56u},
        Slip{"Moorland Exit",1214u,{-3467.47f,0,-75.41f},1660.f,-1.f,false,65u,57u},
        Slip{"East Heights South - Moorland",1214u,{-3519.79f,0,-168.41f},2280.f,-1.f,true,65u,57u},
        Slip{"East Boundary Exit",1063u,{1339.33f,0,-3800.82f},566.f,-1.f,false,66u,58u},
        Slip{"South Coast East - East Boundary",1063u,{1243.67f,0,-3835.44f},1160.f,-1.f,true,66u,58u},
        Slip{"Meadowlark Exit",1119u,{885.24f,0,-3321.55f},718.f,-1.f,false,67u,59u},
        Slip{"South Coast West - Meadowlark",1119u,{964.99f,0,-3327.49f},1322.f,-1.f,true,67u,59u}
    };
    for (const auto& access:additionalAccess) addBeltwaySlip(access);
