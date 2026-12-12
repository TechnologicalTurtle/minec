module;
#include <iostream>
#include <memory>

#include <boost/asio.hpp>
export module minec.player;
export import minec.types;
import minec.net.connection;

export namespace minec
{
    class player
    {
    private:
        std::shared_ptr<connection<player>> connection;

        //********** LOGIN **********//
        /* login_finished (0x1) */      void login_finished(packet_buffer packet)
        {
            std::cerr << "LOGIN_FINISHED\n";
            connection->status = CONFIGURATION;

            packet_buffer login_acknowledged(0x3);
            connection->send_packet(login_acknowledged);

            packet_buffer client_information(0x0);
            client_information.write_string("en_us");
            client_information.write_number<uint8_t>(32); // render distance
            client_information.write_number<uint8_t>(0); // chat mode (enabled, commands only, hidden)
            client_information.write_number<bool>(true); // colored chat enabled?
            client_information.write_number<uint8_t>(0b01111111); // skin parts (bitmask): {0|hat|r. pants|l. pants|r. sleeve|l. sleeve|jacket|cape}
            client_information.write_number<bool>(true); // is main hand right?
            client_information.write_number<bool>(false); // enable chat filtering
            client_information.write_number<bool>(true); // allow server listing (should server list this bot?)
            client_information.write_var_int(2); // particle status (all, decreased, minimal)
            connection->send_packet(client_information);
        }
        /* login_compression (0x1) */   void login_compression(packet_buffer packet)
        {
            connection->compression_threshold = packet.read_var_int();
            std::cerr << "SET COMPRESSION: " << connection->compression_threshold << '\n';
        }

        //********** CONFIGURATION **********//
        /* custom_payload (0x1) TODO profile interface */       void config_custom_payload(packet_buffer packet)
        {
            std::string channel = packet.read_string();
            std::cerr << "CUSTOM PAYLOAD FROM: " << channel << '\n';

            if (channel == "minecraft::brand")
            {
                packet_buffer mcbrand_payload_out(0x2);
                mcbrand_payload_out.write_string("minecraft:brand"); // channel
                mcbrand_payload_out.write_string("minec"); // minecraft client name
                connection->send_packet(mcbrand_payload_out);
            }
        }
        /* finish_configuration (0x3) */                        void config_finish_configuration(packet_buffer packet)
        {
            connection->status = PLAY;

            packet_buffer configuration_acknowledged(0x3);
            connection->send_packet(configuration_acknowledged);
        }
        /* registry_data (0x7) TODO datapacks&everything else */void config_registry_data(packet_buffer packet)
        {
            std::cerr << "REGISTRY DATA: " << packet.read_string() << '\n';
        }
        /* feature_flags (0xD) TODO interface */                void config_feature_flags(packet_buffer packet)
        {
            std::cerr << "FEATURE FLAGS\n";
        }
        /* select_known_packs (0xF) TODO interface&parsing */   void config_select_known_packs(packet_buffer packet)
        {
            std::cerr << "SELECT KNOWN PACKS\n";

            packet_buffer select_known_packs_out(0x7);
            select_known_packs_out.write_var_int(1); // data packs array length
            select_known_packs_out.write_string("minecraft"); // data pack namespace
            select_known_packs_out.write_string("core"); // data pack name
            select_known_packs_out.write_string("26.3"); // mc version
            connection->send_packet(select_known_packs_out);
        }
        /* server_links (0x11) TODO interface&parsing */        void config_server_links(packet_buffer packet)
        {
            std::cerr << "SERVER LINKS\n";
        }

        //********** PLAY **********//
        /* change_difficulty (0xA) TODO interface */        void play_change_difficulty(packet_buffer packet)
        {
            const char* difficulties[] = {"peaceful", "easy", "normal", "hard"};
            std::cerr << "CHANGE DIFFICULTY: " << difficulties[packet.read_var_int()] << '\n';
        }
        /* commands (0x10) TODO interface&parsing */        void play_commands(packet_buffer packet)
        {
            std::cerr << "COMMANDS\n";
        }
        /* entity_event (0x22) TODO everything */           void play_entity_event(packet_buffer packet)
        {
            std::cerr << "ENTITY EVENT\n";
        }
        /* ticking_state (0x82) TODO interface */           void play_ticking_state(packet_buffer packet)
        {
            std::cerr << "TICKING STATE: " << std::bit_cast<float>(packet.read_number<uint32_t>()) << " "
                      << (packet.read_number<bool>()?"(FROZEN)\n":"\n");
        }
        /* ticking_step (0x83) TODO interface */            void play_ticking_step(packet_buffer packet)
        {
            std::cerr << "TICKING STEPS: " << packet.read_var_int() << '\n';
        }

    public:
        static const packet_callback_list<player> default_player_callbacks;

        player(const std::string& server_address, const std::string& username)
            :connection(std::make_shared<minec::connection<minec::player>>(this, &default_player_callbacks))
        {
            connection->start(server_address);

            packet_buffer handshake(0x00);
            handshake.write_var_int(777); // protocol version
            handshake.write_string(server_address); // server address
            handshake.write_number<short>(25565); // port (25565 as usual)
            handshake.write_var_int(2); // intention LOGIN

            packet_buffer login_start(0x00);
            login_start.write_string(username);
            login_start.write_uuid("4fed868c680c4fc28006e12e577c688d"); // uuid

            connection->send_packet(handshake);
            connection->send_packet(login_start);
        }
    };
}

const minec::packet_callback_list<minec::player> minec::player::default_player_callbacks = {
    {},
    {
        {0x2, &player::login_finished},
        {0x3, &player::login_compression}
    },
    {
        {0x1, &player::config_custom_payload},
        {0x3, &player::config_finish_configuration},
        {0x7, &player::config_registry_data},
        {0xD, &player::config_feature_flags},
        {0xF, &player::config_select_known_packs},
        {0x11, &player::config_server_links}
    },
    {
        {0xA, &player::play_change_difficulty},
        {0x10, &player::play_commands},
        {0x22, &player::play_entity_event},
        {0x82, &player::play_ticking_state},
        {0x83, &player::play_ticking_step}
    }
};