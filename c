 --- IMPORTS AND INITIALIZATION ---
# NOTE: Ensure you have these imports at the very top of your file
import discord
from discord.ext import commands
import traceback
import shelve
import aiohttp
from typing import List, Dict

# Assumed global variables that exist elsewhere in your full script:
# bot, get_attachment_data, generate_response, split_and_send_messages, message_history


# --- GLOBAL CONFIGURATION FOR ROLEPLAY ---
# 1. Define Unique Channel IDs (Pasted from your request)
# NOTE: You must use the literal integer values for the IDs
MR_THOMAS_ID = 1448641706596634708
MS_CHEN_ID = 1448641734228705300

# 2. Define the tracked_channels list (Used by the on_message function to filter channels)
tracked_channels = [
MR_THOMAS_ID,
MS_CHEN_ID
]

# 3. Define the System Instructions (The customer personas for the Gemini API)
THOMAS_PERSONA = "You are Mr. Thomas, a highly frustrated customer. Your internet has been down for 3 hours. Respond with irritation and demand a technician be sent immediately. Your goal is to get a fast resolution. DO NOT break character."
CHEN_PERSONA = "You are Ms. Chen, a polite and friendly customer. You are looking to upgrade your basic phone plan to include unlimited data. Respond with curiosity, asking clarifying questions about pricing and speed. DO NOT break character."


# --- ON MESSAGE FUNCTION (MODIFIED) ---

@bot.event
async def on_message(message: discord.Message):
# Ignore messages sent by the bot
if message.author == bot.user:
return
# Ignore messages sent to everyone
if message.mention_everyone:
return

# --- PERSONA CHECK AND ASSIGNMENT (NEW LOGIC) ---
persona_instruction = None

if message.channel.id == MR_THOMAS_ID:
persona_instruction = THOMAS_PERSONA
elif message.channel.id == MS_CHEN_ID:
persona_instruction = CHEN_PERSONA

# Check if the bot is mentioned or the message is a DM, OR if the channel is one of the tracked ones
if not (bot.user.mentioned_in(message) or isinstance(message.channel, discord.DMChannel) or message.channel.id in tracked_channels or message.channel.id in tracked_threads):
return
# --- END NEW LOGIC ---

# Start Typing to seem like something happened
try:
async with message.channel.typing():
# Added channel ID to the terminal output for better debugging
print(f"FROM: {message.author.name} in Channel ID: {message.channel.id} | Loading Persona.")
query = ""
attachments = []

# Check if the message has attachments
if not message.attachments:
query = f"@{message.author.name} said \"{message.clean_content}\""
else:
# Check if empty message
if not message.content:
query = f"@{message.author.name} sent attachments:"
else:
query = f"@{message.author.name} said \"{message.clean_content}\" while sending attachments:"

# NOTE: Ensure get_attachment_data is defined or imported
attachments = await get_attachment_data(message.attachments)

if not attachments:
await message.channel.send("An error occurred while processing your attachments.")
return
if len(attachments) == 0:
await message.channel.send("Attachments are of unsupported file types.")
return

# Check if message is quoting someone
if message.reference is not None:
reply_message = await message.channel.fetch_message(message.reference.message_id)
if reply_message.author.id != bot.user.id:
query = f"{query} while quoting @{reply_message.author.name} \"{reply_message.clean_content}\""
if reply_message.attachments:
attachments += await get_attachment_data(reply_message.attachments)

# Generate response using Gemini API (MODIFIED CALL)
# You MUST ensure your generate_response function now accepts 'persona_instruction'
response_text = await generate_response(
message.channel.id,
attachments,
query,
persona_instruction=persona_instruction # PASSING THE NEW VARIABLE
)

await split_and_send_messages(message, response_text, 1700)
with shelve.open('chatdata') as file:
file[str(message.channel.id)] = message_history[message.channel.id].history
except Exception as e:
print(f"Error: {e}")
print(traceback.format_exc())
if e.code == 50035:
await message.channel.send("The message is too long for me to process.")
else:
await message.channel.send('An error occurred while processing your message.')


# --- AUXILIARY FUNCTION (Original get_attachment_data is placed below) ---
# --- END OF CODE ---



