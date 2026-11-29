#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// game ki window ki chorai aur lambai (level wala hissa, footer ke bagair)
int screen_x = 1136;
int screen_y = 896;

// score ko 6 digits mein badalta hai, e.g. 200 ko "000200" bana deta hai
string pad_score(int score, int digits)
{
	// number ko string mein convert karo
	string s = to_string(score);
	// jab tak digits poore na hon, aage "0" lagate jao
	while ((int)s.size() < digits)
		s = "0" + s;
	return s;
}

// neeche wala footer (HUD) draw karta hai: score, stage, time aur health bar
void draw_hud(RenderWindow &window, Font &font, int levelWidth, int levelHeight, int hudHeight, int score, int timeLeft, int health, int maxHealth, int stage)
{
	// level ke neeche kala rectangle banao, ye footer ka background hai
	RectangleShape bar(Vector2f(levelWidth, hudHeight));
	bar.setPosition(0, levelHeight);
	bar.setFillColor(Color::Black);
	window.draw(bar);

	// ek hi Text object baar baar use hoga, bas string aur position badalti rahegi
	Text text;
	text.setFont(font);
	text.setCharacterSize(50);
	text.setFillColor(Color::White);

	// score likho (pehli line, left side)
	text.setString("SCORE " + pad_score(score, 6));
	text.setPosition(30, levelHeight + 15);
	window.draw(text);

	// stage likho (dusri line, left side)
	text.setString("STAGE 1-" + to_string(stage));
	text.setPosition(30, levelHeight + 65);
	window.draw(text);

	// bacha hua time likho (beech mein)
	text.setString("TIME " + to_string(timeLeft));
	text.setPosition(550, levelHeight + 15);
	window.draw(text);

	// player ka naam likho (right side)
	text.setString("P1");
	text.setPosition(950, levelHeight + 15);
	window.draw(text);

	// health bar: har health point ke liye ek chota dabba
	for (int i = 0; i < maxHealth; i++)
	{
		RectangleShape seg(Vector2f(15, 20));
		seg.setPosition(950 + i * 16, levelHeight + 75);
		// jitni health bachi hai utne dabbe orange, baqi gray (khatam ho chuki health)
		if (i < health)
			seg.setFillColor(Color(255, 160, 0));
		else
			seg.setFillColor(Color(60, 60, 60));
		window.draw(seg);
	}
}

// background aur zameen ke blocks draw karta hai
void display_level(RenderWindow &window, char **lvl, Texture &bgTex, Sprite &bgSprite, Texture &blockTexture, Sprite &blockSprite, const int height, const int width, const int cell_size)
{
	// pehle background draw karo
	window.draw(bgSprite);

	// poore level array mein har cell check karo
	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			// jahan '#' likha hai wahan block draw karo
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite);
			}
		}
	}
}

// player ko neeche girata hai (gravity) aur zameen par rokta hai
void player_gravity(char **lvl, float &offset_y, float &velocityY, bool &onGround, const float &gravity, float &terminal_Velocity, float &player_x, float &player_y, const int cell_size, int &Pheight, int &Pwidth)
{
	// agle frame mein player ki mumkin y position nikalo
	offset_y = player_y;
	offset_y += velocityY;

	// player ke pairon ke neeche 3 jagah (left, right, beech) ka cell dekho
	char bottom_left_down = lvl[(int)(offset_y + Pheight) / cell_size][(int)(player_x) / cell_size];
	char bottom_right_down = lvl[(int)(offset_y + Pheight) / cell_size][(int)(player_x + Pwidth) / cell_size];
	char bottom_mid_down = lvl[(int)(offset_y + Pheight) / cell_size][(int)(player_x + Pwidth / 2) / cell_size];

	// agar kisi bhi jagah block hai to player zameen par hai
	if (bottom_left_down == '#' || bottom_mid_down == '#' || bottom_right_down == '#')
	{
		onGround = true;
	}
	else
	{
		// block nahi hai to player hawa mein hai, neeche girne do
		player_y = offset_y;
		onGround = false;
	}

	// hawa mein ho to gravity se speed barhti hai, lekin terminal velocity se zyada nahi
	if (!onGround)
	{
		velocityY += gravity;
		if (velocityY >= terminal_Velocity)
			velocityY = terminal_Velocity;
	}
	else
	{
		// zameen par ho to girne ki speed zero
		velocityY = 0;
	}
}

int main()
{
	// footer ki height, window itni zyada lambi hogi
	const int hudHeight = 300;
	RenderWindow window(VideoMode(screen_x, screen_y + hudHeight), "VICE: Project Doom", Style::Resize);
	// View se window chhoti ho to bhi sab kuch scale ho kar fit aata hai
	View gameView(FloatRect(0, 0, screen_x, screen_y + hudHeight));
	window.setView(gameView);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	// level ka size: har cell 64 pixel ka, 14 rows aur 18 columns
	const int cell_size = 64;
	const int height = 14;
	const int width = 18;
	char **lvl;

	// background aur block ki images (Texture) aur unke Sprite
	Texture bgTex;
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite;

	// background load karo aur poori screen ke hisaab se scale karo
	bgTex.loadFromFile("Data/bg_level1.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setScale(static_cast<float>(screen_x) / bgTex.getSize().x, static_cast<float>(screen_y) / bgTex.getSize().y);
	bgSprite.setPosition(0, 0);

	// zameen ka block load karo
	blockTexture.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTexture);

	// music load karo, awaaz kam rakho aur baar baar chalao
	Music lvlMusic;

	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	// footer ke text ka font load karo
	Font hudFont;
	hudFont.loadFromFile("Data/hud_font.ttf");

	// footer ka data: score, health, stage aur time ke clocks
	int score = 0;
	int health = 10;
	const int maxHealth = 10;
	int stage = 1;
	// gameClock poore game ka time ginta hai
	Clock gameClock;
	// damageClock se ek second mein sirf ek baar health kam hoti hai
	Clock damageClock;
	// level ka total time (seconds)
	const int levelTime = 200;

	// player ki shuru ki position
	float player_x = 0;
	float player_y = 0;

	// gravity ki value
	const float gravity = 1;

	Texture PlayerTexture;
	Sprite PlayerSprite;

	// player zameen par hai ya nahi
	bool onGround = false;

	float offset_y = 0;
	// neeche ya upar jaane ki speed
	float velocityY = 0;

	float terminal_Velocity = 20;
	const float horizontalSpeed = 200.f;
	// movementClock se frame ke beech ka time (deltaTime) milta hai
	Clock movementClock;
	// animationClock se pata chalta hai kab agli animation frame lagani hai
	Clock animationClock;
	const float animationFrameDuration = 0.15f;
	const float whipAnimationFrameDuration = 0.050f;

	// player ka size
	int PlayerHeight = 96;
	int PlayerWidth = 64;

	// khare hone ki height aur jhukne ki height
	int StandingHeight = 96;

	int CrouchHeight = 70;
	bool isCrouching = false;

	// player ka rukh left ki taraf hai ya right
	bool facingLeft = false;

	// player ki image lagao, 3 guna bara karo
	PlayerTexture.loadFromFile("Data/playerstanding.png");
	PlayerSprite.setTexture(PlayerTexture);
	PlayerSprite.setScale(3.f, 3.f);
	PlayerSprite.setPosition(player_x, player_y);

	// crawler (zameen par rengne wala dushman) ka data
	Texture CrawlerTexture;
	Sprite CrawlerSprite;

	float Crawler_x = 600;
	int Crawler_height = 52;
	// crawler zameen ke upar khara ho
	float Crawler_y = 13 * cell_size - Crawler_height;
	float Crawler_speed = 3;

	CrawlerTexture.loadFromFile("Data/spiked_crawler.png");
	CrawlerSprite.setTexture(CrawlerTexture);
	CrawlerSprite.setScale(0.2, 0.2);
	CrawlerSprite.setPosition(Crawler_x, Crawler_y);

	// blue jumper (uchalne wala dushman) ka data
	Texture BlueJumpingTexture;
	Sprite BlueJumpingSprite;

	float BlueJumping_x = 750;
	int BlueJumping_height = 100;
	float BlueJumping_y = 13 * cell_size - BlueJumping_height;
	float BlueJumping_speed = 3;
	float BlueJumping_velocityY = 0;

	BlueJumpingTexture.loadFromFile("Data/blue_jumping_right.png");
	BlueJumpingSprite.setTexture(BlueJumpingTexture);
	BlueJumpingSprite.setScale(0.3, 0.3);
	BlueJumpingSprite.setPosition(BlueJumping_x, BlueJumping_y);

	// udne wale keray (flying insect) ka data
	Texture FlyingTexture;
	Sprite FlyingSprite;

	float Flying_x = 800;
	float Flying_speed = 4;
	float Flying_y = 400;

	FlyingTexture.loadFromFile("Data/flying_insect_left.png");
	FlyingSprite.setTexture(FlyingTexture);
	FlyingSprite.setScale(0.3, 0.3);
	FlyingSprite.setPosition(Flying_x, Flying_y);

	// level ka 2D array banao (dynamic memory)
	lvl = new char *[height];
	for (int i = 0; i < height; i += 1)
	{
		lvl[i] = new char[width];
	}

	// pehle poora level khali (space) kar do
	for (int i = 0; i < height; i += 1)
		for (int j = 0; j < width; j += 1)
			lvl[i][j] = ' ';

	// sab se neeche wali row (13) mein zameen ke blocks lagao
	for (int j = 0; j < width; j += 1)
		lvl[13][j] = '#';

	// animation ki kaunsi frame chal rahi hai (0 se 3)
	int frame = 0;

	Event ev;
	// main game loop, jab tak window khuli hai chalta rahega
	while (window.isOpen())
	{
		// keyboard aur window ke events check karo
		while (window.pollEvent(ev))
		{
			// window band karne ka button dabaya
			if (ev.type == Event::Closed)
			{
				window.close();
			}

			// A dabane par jump, lekin sirf zameen par hone ki soorat mein
			if (ev.type == Event::KeyPressed)
			{
				if (ev.key.code == Keyboard::A)
				{
					if (onGround)
					{
						velocityY = -20;
						onGround = false;
					}
				}
			}
		}

		// crawler player ki taraf chalta hai
		Crawler_x += Crawler_speed;
		float Crawler_width = 20;
		// screen ke kinare se takraye to ulta mur jaye
		if (Crawler_x < 0 || Crawler_x + Crawler_width > screen_x)
		{
			CrawlerTexture.loadFromFile("Data/spiked_crawler_left.png");
			Crawler_speed = -Crawler_speed;
		}
		// player crawler ke left par hai to left chalo
		if (Crawler_x > player_x)
		{
			CrawlerTexture.loadFromFile("Data/spiked_crawler_left.png");
			Crawler_speed = -3;
		}
		// player crawler ke right par hai to right chalo
		else if (Crawler_x < player_x)
		{
			CrawlerTexture.loadFromFile("Data/spiked_crawler.png");
			Crawler_speed = 3;
		}

		// blue jumper bhi player ki taraf aata hai (x direction mein)
		if (BlueJumping_x < player_x)
		{
			BlueJumpingTexture.loadFromFile("Data/blue_jumping_right.png");
			BlueJumping_x += BlueJumping_speed;
		}
		else if (BlueJumping_x > player_x)
		{
			BlueJumpingTexture.loadFromFile("Data/blue_jumping_left.png");
			BlueJumping_x -= BlueJumping_speed;
		}
		// blue jumper par gravity lagti hai
		BlueJumping_velocityY += gravity;
		BlueJumping_y += BlueJumping_velocityY;
		float BlueJumpingFloorY = 13 * cell_size - BlueJumping_height;
		// zameen se takraye to wapas upar uchalo
		if (BlueJumping_y >= BlueJumpingFloorY)
		{
			BlueJumping_y = BlueJumpingFloorY;
			BlueJumping_velocityY = -15;
		}

		// udne wala keera player ki taraf udta hai (x aur y dono mein)
		if (Flying_x < player_x)
		{
			FlyingTexture.loadFromFile("Data/flying_insect_right.png");
			Flying_x += Flying_speed;
		}
		else if (Flying_x > player_x)
		{
			FlyingTexture.loadFromFile("Data/flying_insect_left.png");
			Flying_x -= Flying_speed;
		}
		if (Flying_y < player_y)
			Flying_y += Flying_speed;
		else if (Flying_y > player_y)
			Flying_y -= Flying_speed;

		// deltaTime: pichle frame se ab tak ka time, itna zyada na ho (max 0.05 sec)
		float deltaTime = movementClock.restart().asSeconds();
		if (deltaTime > 0.05f)
			deltaTime = 0.05f;
		// Down key dabao aur zameen par ho to jhuk jao
		if ((Keyboard::isKeyPressed(Keyboard::Down) && onGround) && !isCrouching)
		{
			isCrouching = true;
			PlayerHeight = StandingHeight;
			player_y += StandingHeight - CrouchHeight;
		}
		// Down chor do to wapas khare ho jao
		else if (!(Keyboard::isKeyPressed(Keyboard::Down) && onGround) && isCrouching)
		{
			isCrouching = false;
			PlayerHeight = StandingHeight;
			player_y -= StandingHeight - CrouchHeight;
		}
		// jhuke hue ho to jhuke hue chalne ki animation
		if (isCrouching)
		{
			// jhuk kar left chalna
			if (Keyboard::isKeyPressed(Keyboard::Left))
			{
				player_x -= 5;
				facingLeft = true;
				// har 0.15 second baad agli frame lagao
				if (animationClock.getElapsedTime().asSeconds() >= animationFrameDuration)
				{
					if (frame == 0)
						PlayerTexture.loadFromFile("Data/playerCrouchingLeft1.png");
					else if (frame == 1)
						PlayerTexture.loadFromFile("Data/playerCrouchingLeft2.png");
					else if (frame == 2)
						PlayerTexture.loadFromFile("Data/playerCrouchingLeft3.png");
					else
						PlayerTexture.loadFromFile("Data/playerCrouchingLeft4.png");
					player_x += horizontalSpeed * deltaTime;
					PlayerSprite.setTexture(PlayerTexture, true);
					// frame 0,1,2,3 phir wapas 0 par
					frame = (frame + 1) % 4;
					animationClock.restart();
				}
			}
			// jhuk kar right chalna
			else if (Keyboard::isKeyPressed(Keyboard::Right))
			{
				player_x += 5;
				facingLeft = false;
				if (animationClock.getElapsedTime().asSeconds() >= animationFrameDuration)
				{
					if (frame == 0)
						PlayerTexture.loadFromFile("Data/playerCrouchingRight1.png");
					else if (frame == 1)
						PlayerTexture.loadFromFile("Data/playerCrouchingRight2.png");
					else if (frame == 2)
						PlayerTexture.loadFromFile("Data/playerCrouchingRight3.png");
					else
						PlayerTexture.loadFromFile("Data/playerCrouchingRight4.png");
					player_x += horizontalSpeed * deltaTime;
					PlayerSprite.setTexture(PlayerTexture, true);
					frame = (frame + 1) % 4;
					animationClock.restart();
				}
			}
			// jhuke hue khare raho (koi key nahi dabi)
			else
			{
				PlayerTexture.loadFromFile("Data/playerCrouchingRight.png");
				PlayerSprite.setTexture(PlayerTexture, true);
			}
		}
		// left chalne ki animation (daudna)
		else if (Keyboard::isKeyPressed(Keyboard::Left))
		{
			player_x -= 10;
			facingLeft = true;
			if (animationClock.getElapsedTime().asSeconds() >= animationFrameDuration)
			{
				if (frame == 0)
					PlayerTexture.loadFromFile("Data/playerRunningLeft1.png");
				else if (frame == 1)
					PlayerTexture.loadFromFile("Data/playerRunningLeft2.png");
				else if (frame == 2)
					PlayerTexture.loadFromFile("Data/playerRunningLeft3.png");
				else
					PlayerTexture.loadFromFile("Data/playerRunningLeft4.png");
				player_x += horizontalSpeed * deltaTime;

				PlayerSprite.setTexture(PlayerTexture, true);
				frame = (frame + 1) % 4;
				animationClock.restart();
			}
		}
		// right chalne ki animation (daudna)
		else if (Keyboard::isKeyPressed(Keyboard::Right))
		{
			player_x += 10;
			facingLeft = false;
			if (animationClock.getElapsedTime().asSeconds() >= animationFrameDuration)
			{
				if (frame == 0)
					PlayerTexture.loadFromFile("Data/playerRunningRight1.png");
				else if (frame == 1)
					PlayerTexture.loadFromFile("Data/playerRunningRight2.png");
				else if (frame == 2)
					PlayerTexture.loadFromFile("Data/playerRunningRight3.png");
				else
					PlayerTexture.loadFromFile("Data/playerRunningRight4.png");
				player_x += horizontalSpeed * deltaTime;

				PlayerSprite.setTexture(PlayerTexture, true);
				frame = (frame + 1) % 4;
				animationClock.restart();
			}
		}
		// S dabao to whip (koray) se hamla, abhi sirf right side ke liye hai
		else if (Keyboard::isKeyPressed(Keyboard::S))
		{
			if (facingLeft == false)
			{
				// whip ki animation tez hai (0.05 sec)
				if (animationClock.getElapsedTime().asSeconds() >= whipAnimationFrameDuration)
				{
					if (frame == 0)
						PlayerTexture.loadFromFile("Data/playerWhipRight1.png");
					else if (frame == 1)
						PlayerTexture.loadFromFile("Data/playerWhipRight2.png");
					else if (frame == 2)
						PlayerTexture.loadFromFile("Data/playerWhipRight3.png");
					else
						PlayerTexture.loadFromFile("Data/playerWhipRight4.png");

					PlayerSprite.setTexture(PlayerTexture, true);
					frame = (frame + 1) % 4;
					animationClock.restart();
				}
			}
		}
		// koi key nahi dabi to khare hue player ki image lagao
		else
		{
			if (facingLeft == true)
			{
				PlayerTexture.loadFromFile("Data/playerstandingleft.png");
				PlayerSprite.setTexture(PlayerTexture, true);
				animationClock.restart();
			}
			else
			{
				PlayerTexture.loadFromFile("Data/playerstanding.png");
				PlayerSprite.setTexture(PlayerTexture, true);
				animationClock.restart();
			}
		}
		// player ko screen ke andar rakho (left aur right kinare se bahar na jaye)
		if (player_x < 0)
			player_x = 0;
		if ((player_x + PlayerWidth) > screen_x)
			player_x = screen_x - PlayerWidth;

		// Escape dabane par game band
		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

		// pichla frame saaf karo
		window.clear();

		// level draw karo aur player par gravity lagao
		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, height, width, cell_size);
		player_gravity(lvl, offset_y, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, PlayerHeight, PlayerWidth);

		// sab sprites ko unki nayi position par rakho
		PlayerSprite.setPosition(player_x, player_y);
		CrawlerSprite.setPosition(Crawler_x, Crawler_y);
		BlueJumpingSprite.setPosition(BlueJumping_x, BlueJumping_y);
		FlyingSprite.setPosition(Flying_x, Flying_y);

		// crawler se takrao: S dabi ho to score barhe, warna health kam
		if (PlayerSprite.getGlobalBounds().intersects(CrawlerSprite.getGlobalBounds()))
		{
			if (Keyboard::isKeyPressed(Keyboard::S))
			{
				score += 100;
				// dushman ko door bhej do (respawn)
				Crawler_x = 900;
			}
			// ek second guzar chuka ho to hi health kam hogi
			else if (damageClock.getElapsedTime().asSeconds() > 1.f && health > 0)
			{
				health--;
				damageClock.restart();
			}
		}
		// blue jumper se takrao
		if (PlayerSprite.getGlobalBounds().intersects(BlueJumpingSprite.getGlobalBounds()))
		{
			if (Keyboard::isKeyPressed(Keyboard::S))
			{
				score += 150;
				BlueJumping_x = 1000;
			}
			else if (damageClock.getElapsedTime().asSeconds() > 1.f && health > 0)
			{
				health--;
				damageClock.restart();
			}
		}
		// udne wale keere se takrao
		if (PlayerSprite.getGlobalBounds().intersects(FlyingSprite.getGlobalBounds()))
		{
			if (Keyboard::isKeyPressed(Keyboard::S))
			{
				score += 200;
				Flying_x = 1000;
				Flying_y = 100;
			}
			else if (damageClock.getElapsedTime().asSeconds() > 1.f && health > 0)
			{
				health--;
				damageClock.restart();
			}
		}

		// player aur dushmano ko draw karo
		window.draw(PlayerSprite);
		window.draw(CrawlerSprite);
		window.draw(BlueJumpingSprite);
		window.draw(FlyingSprite);

		// bacha hua time = total time - ab tak guzra hua time, zero se neeche na jaye
		int timeLeft = levelTime - (int)gameClock.getElapsedTime().asSeconds();
		if (timeLeft < 0)
			timeLeft = 0;

		// footer sab se aakhir mein draw karo taake sab cheezon ke upar nazar aaye
		draw_hud(window, hudFont, screen_x, screen_y, hudHeight, score, timeLeft, health, maxHealth, stage);

		// frame screen par dikhao (har frame mein sirf ek baar)
		window.display();
	}

	// game khatam: music band karo aur dynamic memory wapas karo
	lvlMusic.stop();
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}
