#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Developer check of the Dreamcast AVC converter against the indexed MP4s.

Usage from repository root on Linux with FFmpeg and a native static build
    python3 tests/avc_decode.py LIBS DIRECTORY
LIBS contains ffmpeg-7.1.4/ and host/{libavcodec,libavutil}/.
DIRECTORY contains original files by key as in tools/index_avc_packets.py.
No source or output media are committed. Decoded files are temporary.
"""
import argparse
from array import array
import hashlib
from math import sqrt, cos, sin, pi
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

# RGB565 payloads cross-checked against stock FFmpeg 7.1.6 raw YUV420p.
# Select each 10 Hz picture by display index, expand chroma to full size,
# average each input box and center the result on a black 160x120 frame.
# Include partial edge boxes and the 242:271 pixel aspect of T39701M.
PICTURES = {
    "T14303M": "8eccf5b8c86b41ee095c989b0be85c2792f0a60d37f1df43eb827a37f69f9c5f",
    "T38805M": "cda5b9ec327252edb89dd104eb2b9cd835c9d794a9fd2ddc1e3a35cb91c108ca",
    "T38801M": "455317320d770159cf3fd51e51438a24a88e9c9cdd3dcc16ec31a63e2e2aef5a",
    "T42201M": "bfd3fc7459202824fa59e389988bc6f3272aa2068bd1fff3219ece0d088b3389",
    "T14305M": "72349186e1db2bc8b7b7e84782d0119147417c95e6772e19daf34a44ece21417",
    "T14306M": "1dfb4e3f02d52dc6609c7ee96b9f8549492339a4365a401fc47f4abe3642c803",
    "T41201M": "27a684d8f4d9732ba54d90f7892a1457ebc588b0da0e49dee25819a68b63e24e",
    "832001150": "0c9c958364cba8e8e7edec4b3659ba1bf4953722520b22b5f38e5958fa92529c",
    "HDR-0091": "d9ef6de8e29125af6fb8cfdb24e6c8be4993d37a892b5a521b8827a9c7aeb584",
    "T-43401M": "19aeba13d9159ba503f1f63ae6966719bcf6c58251dd7d47742f339a8fdb01ff",
    "T17718N": "73daa7feefb9707987b2a43ef54d45eecc816b10bb4e74596f44225ed229cd62",
    "T18701M": "595cb5dddd52f9eea2bc36a61407f506e2c5ac149a3bf9a49ec188c32cbfc042",
    "T2102M": "1fdcb8872dccc2dd2413e0ca97139a87110262c0220688a17fb3338427d15dc0",
    "T2202M": "9d8dc0b600fadea8f473011970ef8d1249dc22fbae843c9dfd9e8d3b526641e8",
    "T41802M": "e2c707b8adb1668841df3e2443b4528ce2e8faff2defa51880b031b7525bcbe7",
    "51146": "141cf6f94b59fe44a5953327daf868cf965ad7d5ef34902a44d18cff89177756",
    "6107381": "a74b1b42d060ec5755d4ae04d46e5ca523e5b1d9505c18d51ec48765d32e4985",
    "HDR0006": "478e47a04feb3b87f9858eb9c86c9150bbf137204b9c9fba64cdb059607148e3",
    "HDR0015": "a07cc841c013d86d00e6525a57afc4d7c59a121f2a578586ede01226a66648b0",
    "HDR0070": "43a57251ca0bfc0b15a8e7f0691cb92b5223486d92225ffca3f2db9bdb9ec48c",
    "HDR0074": "d14f03c8fe7223e624fc9cd9cb2a0ccccded6cb57a0ab527979293b406e6de08",
    "HDR0102": "8b36ef65bfb3c85cc05534d9a13db8ed09c9e0ba3f46587fbc528c7fc5e2a4c3",
    "HDR0139": "ad0e684d0b41c8a9c882ae911ef353e5a74a588a60de8b80cd2dc5c9746addaf",
    "MK51031": "e4a7489fad09fd4f53b2b4dd0ea083189ec9085be493a43b6c0d04aac3582a46",
    "T1102M": "c55725a6d06d67622aefb0bfd78b499c41ea83d51e7f5ae77eb416a6f822df19",
    "T12504N": "5bd6a78727e5b487964c244e10a72b14a1d261dd9014071132fcf0fe0ba1f1b3",
    "T16601M": "1b400fc5631704f4da77126271f1f3535b1a18d22f5e7ab279203660f3dc1465",
    "T16801M": "ac423dfd3b628c300224ac7f2dcbcf227fde32d63e2052711e670ffc63ed7838",
    "T17708N": "663408fe616aa1404c418aaa7cfff398eeb86ac5dc14221ad1426034f18c1155",
    "T18801M": "a92eb52a872612897477bba291e02affdca54e18b7e04f4d19a23b8b7d6f67fd",
    "T20101M": "fe929e78a1deec79318bf3df81c77802af2ae6e69d5bc181f18df5636ed24092",
    "T20111M": "54e5dfd7ce2bd38b7eb80e0a206125c285b6cd6aca18e9cbeda482b8fbe22d87",
    "T20112M": "f46cf38d4979ad58c60d4fb148a56192b4d70904498c0e1c188ed36518dbfedb",
    "T20501M": "d15b2c7ecc2583c4028b252ec6e74997b3e4f67847f13f7a09d22d28927f8f92",
    "T20502M": "30f3a16092e2efddce52466b054bdfd61c3a8e021d0fe44717ba04da169c05a8",
    "T22001M": "1c2928c4a1d12fed7ce646efa4b46026889a46730f65e2919a5d25a9eb9c4666",
    "T22904N": "d2d7ee29b2edeaf5c9fc134277bf75a1cc6ffbd8907b8230a299306209e8f489",
    "T28202M": "a6e305317fd7fbb6e3c109f5404d4c080eed6ca4f14706fb0603f57337fa1994",
    "T36810N": "3f286efcc1bcc67c80478fc5f0436ecbd74e396c61fa09c9b39f9a1df0bb3f8a",
    "T36812N": "9970c8853e22daee14591068e3df58d099875fe1172171d73820184d16c2e005",
    "T37901M": "39635f49cb29248579b818c0997d413e647c84b0a2e9a0b470a97a23ae5fc9bd",
    "T39101M": "ed731eb7bf0cf499da5e25b4dcd57e4d8238e338d32b28fcda17dcd0d517da5e",
    "T39102M": "0c97ac4ba1af40a5cbf6459b5a0d7ec7ed1eb62b631625cf3577d97bd20114e7",
    "T39801M": "ca5876d54e62829f987686cf8d7b0ba8e8689ea471f60191dcfa4dc38f61bdf0",
    "T39802M": "a1e48cd87405e24ef5578a944951f7b4711e95eb01a7ee45d01b1cd18eb7097f",
    "T40207N": "0f005d0e458270b1b3917fe1589e38b227d6c771e9d31ed6f99304c50df52477",
    "T41001M": "6c7d4f083014b5efba44232a3f1f9f7994250f47426a7dd8457606ae32190aa4",
    "T41003M": "f2986215f0d316fce489a46790d9f670aa67898075a2c96969f0e1639acdbc8b",
    "T41004M": "c7f4c57946e60bf8cd2209c17cd70f0a843e4d8d2a15841a31364e2898f4f341",
    "T41005M": "077296444495847540e2a2f63107e7b9a1e5c2efcd7dfcafcdfa82d4326549b3",
    "T41006M": "d22a3032a9a32037cd7e9e881f9377c5f3f0eb07692eb26b23e640e662165408",
    "T41007M": "4aa3c98dfe34019632958f60b6b8715e76c5c98e53fe30a181ff6528ba043be7",
    "T41501M": "21e30516706dfa989049d31e96a7acf64c4c934feb848a9c8ae5361c00fee47d",
    "T41801M": "1198e085b4e0503bf15168d8617f0ef913a0cab1b5807b8bafb007351b6de46f",
    "T41903N": "200354f2b2ae4a5f9f5f64139a7d3c6d7a9369897123b14a9631353eca96af92",
    "T42401M": "42af9c7f8bce76b357bb74622241be0511384be3b7cdd917a4b23e9b728e3688",
    "T42903M": "88ad018c5e411d31434bc40cf5db23c7fee7c59e6cf75b000b61fdaf201690a4",
    "T44702M": "b8831f2da24c4bda707fa197a05fa90c58fdbf69d9858a40d601ca13ff9b1b29",
    "T45701M": "3cfea70bb8c20e0f1d9783c635cd61b64f5f22a82df7df1021ad7edeca414d9f",
    "T45702M": "ab457b53a585e35a7c23de2bd96186f836f09ced473934378d7cee3723867f7c",
    "T45703M": "c5145180162c66938750b80045c187abbb711c758ca8128c2a3f4ddadbf9e687",
    "T45704M": "182ebaf090ad6dd2e9c642d240fbdc3e0ed1ca064d17e332494781774e906fe8",
    "T45705M": "58d4c54d53d0348661814d284980f5388270f6cec30f1fc3588a6b47b5c8ee06",
    "T45706M": "e11a8329f02e12752bda0484f89f32733220d12ffeaee1657f5c90e50c243966",
    "T45707M": "6d6ce0a8cebd60a3320a9da3c8917155cf585295aeb44e56c85bb78ec7d421aa",
    "T46701M": "53da21cc87ede3334c2dcef988d2e8f9fca8fc505dfd6398fa3cb4ed5a35eb33",
    "T47110M": "f9ff63abd5bfe847d88d039150161e571529a77ed6dce7b634224f376088e818",
    "T5205M": "ca563915bc017327faa6c668e079d7f963eaefe699867c70ce8d428571ea1853",
    "T5801M": "1682941df475b647bcf5a56f00f64f8301f23234df74d98f89c43b6196ab84e0",
    "T6807M": "8ad15059d7f03507b088ce66896726112b29eb4e7169e321dd36a7ad02a03323",
    "T8101N": "a1679e5e7643b84b9d83573c5050f96c0dc24e94b0f9bc8179be289b200829b1",
    "T8107N": "e3dae84dc6cd6c8d90ceb2b8fc23d170bc75da54a749791810698f28e1ffa6ba",
    "T8113N": "573580468247a4beb13bf3b8e79c6ecf6e136ed5c14435cbe6d4cd57528d2f8d",
    "T8115N": "af6b3cde25eb72167ba6b46ec214bc0bd425723e2188e83a9815631ba7353338",
    "T9503M": "d0efed8b369c751d5686cd2ba3e6e0b83cf3205a585b0216b449fabfe513dbeb",
    "T9504M": "80d17aed43562e703d487df266cb2ad1b09ab3fc2f18435e73bb1ee419d123aa",
    "T9507M": "26b4a8bcb9469b7cc550e78c3907469c1d63e4112a947d2f642f9f8bd835a479",
    "T9902M": "07d89647fe04de2d4126389eb94f83408912907b0493f50930b8d419b9e117c5",
    "T6805M": "5df9c7c4c2f7bee048990d22a8efd03f01a4c7caf1cdc78d6d85efd8abc93e65",
    "T6809M": "dc78fa5a8561842f784c2434139e641a31c980db4cbeaf14c90931418321abea",
    "T34101M": "03c3309a322c58d4586e4279b322ee1d5be717bd985ff658846772ad946e86eb",
    "T43801M": "141987201f3b4749418f4c5fb195c604c1ea7d5cecb6285af0b0f6b7fb4645ff",
    "T1240M": "e33a837eb684395c0b574864fb405b464a576a81f5a0e41594334c836775ea25",
    "HDR0172": "96087ed8a1a14337771c91a976087ce6d282bd0abbcff980b339846cc7ccea29",
    "T46901M": "60ab126ab642d03b1ce4a6547b7c19090e4ca05d84e6b52343c5fc79114c2097",
    "T1232M": "a3bc5ac3c506ba90711605979406e90557ccb7738c16e0af5bf7b2e1064fed13",
    "T46502M": "25b480cbb44ac80226824710b3b6d81fd0cb093def0be85dd39e82376b71af65",
    "T9505M": "85282710f6e7d0928b75af1718b8fb2697dfb5e60959102c2cc05ef089d003c0",
    "T1226M": "55d09805b00d66f0acd233177eef0ac57ab601e3bcccda4ed375ac518536de3b",
    "T1227M": "a21628e031c87dc8d8086f241338e51b99d87f1e805f256efef85e4d9852047c",
    "T1228M": "b79282bae3b43c7be118e3df719663a70eb7c11ba34405fc0224aa83998366ea",
    "T1229M": "c8684f16699c6220cc3b69d4d288f8a1f7bfe57361f0705f2a2a1b65b9fb5d73",
    "T18804M": "630ef4cf2805ead181e076eacabb3b4b8bc7d4cac3940f6e1f2f521223207b40",
    "T37904M": "0b87bed42fe17600f1911441713c66394675ddcfb65b9ed80ec15c08cbc9fca4",
    "T1212M": "7541c508f797ec5ffcffe6fcbd18bca9a70b30ecee17f5d1628d331804e7f994",
    "T45401D50": "db2b927a22d2ed61f8d44f2b492e5cd0dbfdb501263e4e106e1935ced55251e6",
    "T46512M": "4971b7ea2c0af4b338dacf9d1d3983c58dae903a27b468b0818143a6288fdd2b",
    "T19504M": "1813aac7a49c0721724721a7add637747cd9ad4d5961fbd269012c741808bc20",
    "HDR0055": "3b7f1daebad481682687c67f27d774a26463c5c8b6dcb6594e0f6b59cd0a1326",
    "HDR0090": "5d18ee5ded43402962a99e2c64a6f2c8e2e2522254d5b330c003c03d94d99947",
    "T20117M": "ca0560b9d8b9a59aee78d301b9b6a6266250068dfd76f2f79990b42b8e9fd823",
    "T46902M": "b7e4b1e744c6b8f5c823e2c131b32c0c37bf96bb057dd9213ea08208429418d5",
    "T37910M": "c64d0b13b011460e9dfa0b1b58f0ee10b46eaae75983b9ec289abaa513c9f829",
    "T27901M": "c3e94b6143e94a8f51c6850f2e23fd0f71832213bfd91278a857b269a812c4c0",
    "T13305M": "b6e8f23c20e5069ffb92f37bcab71b4b36430222bab2b058adf6db3474a92e9c",
    "T47102M": "e9e5a868e6172aa1727eaca6875d455edc0d5cbf64fb45f82865b90b592d0bb1",
    "T14301M": "da29c4cbc5b8d7fa51cd8f9e2070eaaa21a21e7dbdf34f2598783e5facac2619",
    "T9905M": "7784edc145e33fa773762e9cd50f802ad517523c987b3a1db4f73eac46384f8f",
    "T2501M": "1b66cd314fd6d2ecd05100386b8f778220c479aa8a00daed4932bd117eeb30a8",
    "T4401M": "89dbdd496557d2494425a563798583212e227640730dc6ab76d372ad2942720c",
    "HDR0116": "5327cb5624a49fd0cf95dbf7cfe867bd0ede7d3327df8a670ca978afd3e35ee2",
    "T5203M": "1447dd79113c23e19194406793c09600f1d8bbfe57f968330570ca265f15bd79",
    "T2204M": "6364e89f66946ee8d15d92c62cfd1aa76de9a7d5886d7ea917ef7e74fce5e6b0",
    "T46510M": "f2f7712e8736f77a8fe191cab8b62b0102ed60cb7e84da649ea1128bfbfe6a8d",
    "T19707M": "174449e069aa7680d8469694c12772b9f317e28a33a207c76751f88ce2b3f909",
    "T19702M": "d3cb6190fc16ea0e4c32d7529168f99a213d78cae351221d169f3518d007f5d9",
    "T18702M": "b70a0ac1522b036a6d6e5f3928281fa08a60dd3f15f2a2c783748de90545557e",
    "T46515M": "68c7f18545bb58c7039a5f8af174f718968d1656c276701b8087e257b101b637",
    "T7604M": "fcf4d8d6d5c9dfdbd315bc695aff70160b4226302064882316d02502b8775bb1",
    "T37903M": "723b0b681c386723c8e2605c72795e1e5d80a5268e339d5e8a19147075701a05",
    "T19703M": "e930503bdd0dea11857a24816566bcd638eaf599cfc884331e386691fbee0e39",
    "HDR0057": "70928b73f8620f54d4305c4a047e2e98d69ae83503a3e7ac01dc66322e0bb699",
    "T38704M": "6dba132413fb76e4b35d1ba2ca4b9d8dd06c1fbf98708b3cb3e92b92c1f41644",
    "T20109M": "11a09ba482bd8f4868e2ed6fd9da30f762ca3f90f7eb38a5cd7c29d3637e67d6",
    "T19501M": "51996369dab2896fafaaa71eadd029412727346ab89d8b0c4b1d319a8c4ebb56",
    "T30001M": "cf78fe688ae00811239fbe3d03a212b50b09da72abeb7366920c3dea2a12aa7a",
    "T1301M": "74192d6677fcf3fcd22f0e1baed1b85e5a96970529b483dfb63ac4d1514c464c",
    "HDR0044": "35beb6c0e68ece1d43ae833682d5fa0257f98560519318ed58ec2c156b6a1ef5",
    "T19502M": "9cbf0985ec540993020662aba27b1e17a6cec65316d619e703e020c0d2e0cb9a",
    "T46202M": "cdc4bc2fa08fac3561d1be0ef2fd59f6263ab46ad78295700f1f50e3a46bdaf4",
    "T40001M": "4ec6c6e2cf5db7f58895b685de11ed1728f5bcdae7078110ae740c87fa2b8b33",
    "T14304M": "4b57ec68f7ebb297f9d6e671216902122a1b937d1a21a1cb710167452a21dfe8",
    "HDR0126": "84d4e201e8675193220d25fc398c5956b1ef8fad68ba1fa9e22e0cafd3f79f9c",
    "HDR0183": "f3657a1353c5a9ef995a342eedaff7bdcf9ec9e12e99bdb44f37aab9300bf261",
    "T40802M": "7aa9f852d4cef9774a0e5de685cf73b3e04438b67f8fb13f80f2e5a340a31636",
    "HDR0072": "a31ab14fdf51d1f5ad53b1777a67aa6a708a4f94f7468fa66d16df1cafbbc925",
    "HDR0082": "2ddcd5329c9d548cfeb9e40df5d7ba3b1f72c615bfa3972e92dc1a147a9c68cc",
    "HDR0191": "985c84f4e11b91820a6543fff2dd457653cea4ba59b0a3d727cc07b5c939a15d",
    "HDR0185": "d687c187b7c9b10ec048cc949992dd0ffaef533d6eb0c74cdf7beaef40c5a54f",
    "HDR0184": "8a6f38e2577078f4f2db9e645e3bb7d00142ef3781915ec38b4e32cd0d3d6180",
    "T7607M": "7bd77f054e3225ab8bf160c176d4b6b84e1ea842359c94ed5fe22d5b75e6f6f3",
    "T20104M": "3ab4f57ededaaa4502b581cd71ea43152ad56e06f8e32f3ca2f0d5fbe7a5e1fa",
    "T35101M": "9267c0a066c9d4c33dcc7ceac84e0cc59244643a283b93e7a49fe851b1b25b9f",
    "T47402M": "95025629f37c3855953cb998fadc3d808a6f4b43fef155ffa00382d3efdb9008",
    "T20132M": "258d2d1c637979aeb9d9b7fc9dc6bd226715dbe90cffeb7a3fb127e61fd19f1e",
    "T9102M": "ab489a8eaa361cd8483da8561781e0f85d193f392e9b3025a1ec9350fea625ae",
    "T8105D50": "f2259f0c9d3419a8fab9da2ab735a348ffe81ab50645c5f383ca96d38f54aa6e",
    "T1230M": "91f2e41ff674db5f64cbe1476554593316b1a1c8289f54d9c5a28e2226f7841e",
    "T19725M": "fea43b9b166a1d3a2455d2e61d7b458375fc3f24b5ea94391d16419a1b28fe9f",
    "T46508M": "1b5f7a323bc28375be40931c9def6d0a7f9354efad28e5316eefb1e46fccf763",
    "T41101M": "dc39d1dc88129271cb1224281395203ac9c95d6eed533c09d45221418d25d904",
    "T20602M": "009c96d01b9f528f68fd5ca33f7917ccadd14b947a83366056fde4c2de92133f",
    "T37911M": "5042b7986b4bea74de685615b3ddfb63e005cc570cb56a2b27896ce40facd0da",
    "T5204M": "6c5f757c2236944a9e4f062ec51b56b0f3ff3e0887d058e8e0ecb4aa5c6a0444",
    "T44401M": "442508d2af2b556e9b44bfb3803abe2b4ce05d9756eff7852deb8cfc25a109e5",
    "T19710M": "f77d963fd4f125b275f5a5ff48d367860a69a391f77e3cb41f46f1fae2182d97",
    "T20601M": "dcea2f6ba93c99c79db973cf7ec23e8c86f5a8611be94a536511a321b22f4aef",
    "T35404M": "ad87ffb3363509565f9a62569cc553e87a9264830ebacbf28e486c4f7925393a",
    "T19701M": "2a51a4f8165ec3467ba47b13973abfb511ceacfeeba4a872a05e862786eec05e",
    "T9104M": "70953018848f2e34776e5bbf29007b15a635ac6ece5262636897bf99ae38be9e",
    "T35403M": "eb0a807d64553c62692bdce10210c05d7e5b482497eb402edc6ac32cce005cc7",
    "T5302M": "d79b44557fe0a18743e63a0043b59ca3675664c8e3588d97652d5d453ea3b3e0",
    "T7606M": "9b506faff8e69ae9cd9f764721bfeab7fea791c5316d51011ea01614b62010e9",
    "T18704M": "8a9fd7535889822fa0cdda3fe88935165d5c9e8d404df3740b78c33263063ceb",
    "T37907M": "a0e32ba30c85ae161eb68d69ee327437afd605dee2cf0779b761ae11ffd51cc1",
    "T19705M": "97e691d6655745c5381cbc65551745865cd5fd60a4abe5a39753809b061258a8",
    "T27801M": "37586959d145697dd25bdaae22e244484adf546c964bb311debdb67accc63550",
    "T18712M": "bf920b969eb59672171778bbca038f296c9afca6c6b64a5110036b6f82f74a1e",
    "T3106M": "6740b446e08e255d2a902c95f604cae7360aaded6e5b970697da9cdd4e369704",
    "T20116M": "5e7edb92bc346c8b371d4e3b34522ab237b9bdb9723eedf78125bee8cec4fccb",
    "HDR0050": "3f039ad0ce574426f64c054a1c063ad9ae095611aea0e763a81530854dc58b88",
    "HDR0071": "e1b0df20cd4cda4fceef784df4e1e1d5b0a7018987b59b3779bb76420ec3d15a",
    "HDR0065": "013d810886337f0005c7ea1b836689cc12304268b25bddc4163b0514f1c386a1",
    "T46514M": "376d2c36aa647b87c3d7fd6e7c1bd17216efc2215de2fc7c0699493a14728862",
    "T46506M": "5c2dabea5299812c1be2760048b1a61728b9d04528a970a28ef47ec2fb36afb9",
    "T19713M": "11df16e73786dc199faf38b2441e7823c54ffbad397d1d63fcdfef3e4988da67",
    "T47105M": "66735b3f469cd3e2f88ea36260f87857eec67de44ddca706458fca0f84da1384",
    "T22101M": "6cb007256e765cdda0a27eae2846110511ae093e391ddeae21035031edbcd496",
    "T20133M": "70b7472ad6c961569600f1ad91f9731d5b1e69525de728a84cbb3f0a32f67876",
    "T46516M": "3dd50213ab1b5fb61b0912b2956639943b260788aa6af714aa3b68c673cc7013",
    "T40401N": "e2750c00651baa730e0070087975d940403dc95fe1f3862ab6763294c7e914da",
    "T47109M": "e758760f82d971ec2332eeca2d96dc4971406611898a0c178dde618268d71970",
    "T36701M": "f109b784ec76a17ec8c72e916bbe5eb4777829fb32176fc3ff8af8bfe03a43f7",
    "T37001M": "72281e589daf93c5c277ca65440b4ef3ba3ecf4ebedb43fe11a191f6cae1c95a",
    "T45501M": "62254782829130f3a927c4a12a72c02b5ac44b989a653925d91c5e6f9d2925df",
    "T19503M": "d29a2afccc3f906fde19d1c82f08b2ec1806eb2f1604ab9bbc0eead6849bb0f4",
    "T46101M": "6cd58a5dce9460aa22603672c47b165b294124c9ab863898959b1e71d6823bca",
    "T7001D50": "5019b741fa2aa0b680ef0eb0c3dba11af3c0ff78aefe7580221db40426c3ba2c",
    "HDR0064": "1a4a08d3c43a1b856269222cd5cc4716179e9e94086921ec986ce9543c078fd7",
    "T2201M": "2dee2d567012928332284b3e39507f8961571d047f37bee503072f9a6e5458d8",
    "T20103M": "330b43fd0dfe842b78db30c80f7fb8952e0399642e76aae6d9ebcfb788e484ec",
    "T23203M": "23b9766c3c70d9d10e172e2f3896fd4384b4a27ce3dda6eabf131d5fbfec694f",
    "HDR0022": "9090fcfde86169cebd23657c320b7333e82b817d5d3a5245e21784fae72b5698",
    "HDR0173": "733123fc5aca84397e667afd5c83f0b9e40b5ec83978a9d4366908ab5ada6f77",
    "T7603M": "c0a760544f8a453b0020c87d4d58755f267637290ce29024dcd77315e7c9d5cd",
    "T39701M": "9995b0af18ec38d2779388c42d366b0a434b7bdb7d02be431da85a2c399ee596",
    "T23206M": "9ffed425d2d8eefc596a4853a108514cb847114e4b8df079281b4296deb4a94f",
    "HDR0024": "b0707b7f9ea2306f0d43429f2c9f1c25aad65d77637100d993d08b97ffecb08f",
    "T39403M": "62c6145d06049ad7c8aab58c8bd1cf7ab6b9df616c35ccba50eeec129b7b7a26",
    "T44701M": "aaf74c75e6f79b57f836e32a0c09f4401e7864e9cfd760fb7e7332060bd6bbe4",
    "T38703M": "a6246dd465086a97ac104a71df94eb37075ec8cc05be848e318847189a19c00d",
    "T40901M": "100b63a896be57580ed5d1c9998d0aeccd0e5be708ee88e110ddbda1beab51aa",
    "T45003D50": "ca2e24d5c83e2839bb92f4725393a6b2a5aa55e1694a37d1c28eaf393b55bfa5",
}

# Only these pinned MP4s have no audio track. Keep them separate from
# sources whose tracks decode to silence during the preview window.
VIDEO_ONLY = {
    "T37001M", "T19503M", "T46101M", "HDR0064", "T2201M", "T20103M",
    "HDR0022", "HDR0173", "T7603M", "T39701M", "T23206M", "HDR0024",
}


def build(libs, output):
    host = libs / "host"
    wraps = ["malloc", "calloc", "posix_memalign", "free", "realloc",
             "avcodec_send_packet", "avcodec_receive_frame"]
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra",
                    "-Werror", "-Wpedantic", "-Isrc/preview_avc", "-I", host,
                    "-I", libs / "ffmpeg-7.1.4", "src/preview_avc/decode.c",
                    "tests/avc_decode.c", host / "libavcodec/libavcodec.a",
                    host / "libavutil/libavutil.a", "-lm",
                    *("-Wl,--wrap=" + name for name in wraps), "-o", output], check=True)


def check_mp3(path, pcm):
    # K-UI rounds a half-sample forward when converting 24 to 16 kHz.
    # FFmpeg's default resampler instead interpolates at fractional times.
    # Decode only to native stereo and independently reconstruct the 7 kHz
    # Hamming-windowed sinc and sample centres in double precision.
    decoded = array("f", subprocess.check_output([
        "ffmpeg", "-v", "error", "-copyts", "-i", path, "-map", "0:a:0",
        "-t", "10.1", "-f", "f32le", "-"]))
    raw = [0.0] * 12 + [(a+b)*16384 for a, b in zip(decoded[::2], decoded[1::2])]
    taps = []
    for i in range(-12, 13):
        x = pi * i * 14000 / 24000
        taps.append((sin(x)/x if x else 1) * (0.54 + 0.46*cos(pi*i/12)))
    coeff = [c/sum(taps) for c in taps]
    peak_error = 0
    for j, sample in enumerate(pcm):
        start = (3*j+1)//2
        value = sum(c * raw[start+i] for i, c in enumerate(coeff))
        expected = int(max(-32768, min(32767, value)))
        peak_error = max(peak_error, abs(sample-expected))
    assert peak_error <= 2, (path.name, peak_error)
    return peak_error


def check(key, folder, work):
    filename = key + ".kpv"
    result = (work / "normal" / filename).read_bytes()
    assert result == (work / "reference" / filename).read_bytes(), key
    assert result[:16] == struct.pack("<4sHHHHI", b"KPV2", 160, 120, 10, 16000, 100)
    assert hashlib.sha256(result[16:3840016]).hexdigest() == PICTURES[key], key
    path = folder / (key + ".mp4")
    pcm = array("h", result[3840016:])
    assert len(pcm) == 160000, key
    rate = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams", "a:0",
                                    "-show_entries", "stream=sample_rate", "-of", "csv=p=0", path]).strip()
    if key in VIDEO_ONLY:
        assert not rate and not any(pcm), (key, "expected video-only source and silent PCM")
        print(f"PASS {key} exact KPV2 vs full decode, 100 matching frames, video-only with silent PCM")
        return
    assert rate, (key, "missing source soundtrack")
    # Force the indexed audio track even when an alternate AC-3 track exists.
    # Align it to t=0, including silence before a late first packet.
    ref = array("h", subprocess.check_output([
        "ffmpeg", "-v", "error", "-copyts", "-i", path,
        "-map", "0:a:0", "-t", "10", "-ac", "1", "-af", "aresample=16000:first_pts=0",
        "-f", "s16le", "-"]))
    assert len(ref) == 160000, key
    # Morita no Saikyou Reversi opens in silence. Kuon no Kizuna has
    # an MP3 track that decodes to silence for the entire recording.
    if key in {"T39102M", "T36701M"}:
        assert not any(ref) and not any(pcm), key
        print(f"PASS {key} exact KPV2 vs full decode, 100 matching frames, silent PCM")
        return
    assert any(pcm) and any(ref), (key, "unexpected silence")
    # Resampler details differ. Compare the entire ten-second waveform.
    similarity = (sum(a*b for a, b in zip(pcm, ref)) /
                  sqrt(sum(a*a for a in pcm)*sum(b*b for b in ref)))
    if int(rate) == 24000:
        peak_error = check_mp3(path, pcm)
        print(f"PASS {key} native 24 kHz reference, maximum sample difference {peak_error}")
    else:
        assert similarity > 0.99, (key, similarity)
    print(f"PASS {key} exact KPV2 vs full decode, 100 matching frames, PCM similarity {similarity:.6f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("libs", type=Path)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    assert sys.byteorder == "little"
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
    from index_avc_packets import ORIGINALS
    assert PICTURES.keys() == dict(ORIGINALS).keys()
    assert VIDEO_ONLY <= PICTURES.keys()
    subprocess.run([sys.executable, "tools/index_avc_packets.py", args.directory, "--check"], check=True)
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        binary = work / "decode"
        build(args.libs, binary)
        for mode in ("normal", "reference"):
            (work / mode).mkdir()
        # Keep only one pair of 4 MB outputs on disk at a time.
        for key, _ in ORIGINALS:
            for mode in ("normal", "reference"):
                subprocess.run([binary, args.directory, work / mode, mode, key], check=True)
            check(key, args.directory, work)
            for mode in ("normal", "reference"):
                (work / mode / (key + ".kpv")).unlink()


if __name__ == "__main__":
    main()
